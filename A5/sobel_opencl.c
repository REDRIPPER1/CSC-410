#define CL_TARGET_OPENCL_VERSION 120
#include <CL/cl.h>

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

static const char *sobel_kernel_source =
    "__kernel void sobel(__global const uchar *input, "
    "                    __global uchar *output, int width, int height) {\n"
    "    int row = (int)get_global_id(0);\n"
    "    int col = (int)get_global_id(1);\n"
    "    if (row <= 0 || row >= height - 1 || "
    "col <= 0 || col >= width - 1) return;\n"
    "    const int gx[9] = {-1, 0, 1, -2, 0, 2, -1, 0, 1};\n"
    "    const int gy[9] = {-1, -2, -1, 0, 0, 0, 1, 2, 1};\n"
    "    for (int channel = 0; channel < 3; ++channel) {\n"
    "        float sum_x = 0.0f, sum_y = 0.0f;\n"
    "        for (int ky = -1; ky <= 1; ++ky) {\n"
    "            for (int kx = -1; kx <= 1; ++kx) {\n"
    "                int kernel_index = (ky + 1) * 3 + kx + 1;\n"
    "                int pixel = ((row + ky) * width + col + kx) * 3 "
    "+ channel;\n"
    "                float value = (float)input[pixel];\n"
    "                sum_x += value * (float)gx[kernel_index];\n"
    "                sum_y += value * (float)gy[kernel_index];\n"
    "            }\n"
    "        }\n"
    "        float magnitude = 2.0f * sqrt(sum_x * sum_x + sum_y * sum_y);\n"
    "        magnitude = clamp(magnitude, 0.0f, 255.0f);\n"
    "        int output_index = (row * width + col) * 3 + channel;\n"
    "        output[output_index] = convert_uchar_rtz(magnitude);\n"
    "    }\n"
    "}\n";

static int choose_device(cl_platform_id *selected_platform,
                         cl_device_id *selected_device)
{
    cl_uint platform_count = 0;
    cl_int error = clGetPlatformIDs(0, NULL, &platform_count);
    if (error != CL_SUCCESS || platform_count == 0) {
        fprintf(stderr, "Error: No OpenCL platforms are available (%d).\n",
                error);
        return 0;
    }

    cl_platform_id *platforms =
        (cl_platform_id *)malloc(platform_count * sizeof(*platforms));
    if (!platforms) {
        fprintf(stderr, "Error: Could not allocate OpenCL platform list.\n");
        return 0;
    }

    error = clGetPlatformIDs(platform_count, platforms, NULL);
    if (error != CL_SUCCESS) {
        fprintf(stderr, "Error: Could not list OpenCL platforms (%d).\n",
                error);
        free(platforms);
        return 0;
    }

    int found = 0;
    for (cl_uint i = 0; i < platform_count && !found; ++i) {
        error = clGetDeviceIDs(platforms[i], CL_DEVICE_TYPE_GPU, 1,
                               selected_device, NULL);
        if (error == CL_SUCCESS) {
            *selected_platform = platforms[i];
            found = 1;
        }
    }
    for (cl_uint i = 0; i < platform_count && !found; ++i) {
        error = clGetDeviceIDs(platforms[i], CL_DEVICE_TYPE_ALL, 1,
                               selected_device, NULL);
        if (error == CL_SUCCESS) {
            *selected_platform = platforms[i];
            found = 1;
        }
    }

    free(platforms);
    if (!found)
        fprintf(stderr, "Error: No usable OpenCL devices are available.\n");
    return found;
}

static int run_sobel_opencl(const unsigned char *input,
                            unsigned char *output, int width, int height,
                            size_t image_bytes, double *elapsed_seconds)
{
    cl_platform_id platform = NULL;
    cl_device_id device = NULL;
    cl_context context = NULL;
    cl_command_queue queue = NULL;
    cl_program program = NULL;
    cl_kernel kernel = NULL;
    cl_mem input_buffer = NULL;
    cl_mem output_buffer = NULL;
    cl_int error = CL_SUCCESS;
    int success = 0;

    if (!choose_device(&platform, &device))
        goto cleanup;

    char device_name[256] = {0};
    error = clGetDeviceInfo(device, CL_DEVICE_NAME, sizeof(device_name),
                            device_name, NULL);
    if (error == CL_SUCCESS)
        printf("OpenCL device: %s\n", device_name);
    else
        fprintf(stderr, "Warning: Could not read OpenCL device name (%d).\n",
                error);

    context = clCreateContext(NULL, 1, &device, NULL, NULL, &error);
    if (!context || error != CL_SUCCESS) {
        fprintf(stderr, "Error: Could not create OpenCL context (%d).\n",
                error);
        goto cleanup;
    }
    queue = clCreateCommandQueue(context, device, 0, &error);
    if (!queue || error != CL_SUCCESS) {
        fprintf(stderr, "Error: Could not create OpenCL command queue (%d).\n",
                error);
        goto cleanup;
    }
    program = clCreateProgramWithSource(context, 1, &sobel_kernel_source,
                                        NULL, &error);
    if (!program || error != CL_SUCCESS) {
        fprintf(stderr, "Error: Could not create OpenCL program (%d).\n",
                error);
        goto cleanup;
    }
    error = clBuildProgram(program, 1, &device, NULL, NULL, NULL);
    if (error != CL_SUCCESS) {
        size_t log_size = 0;
        clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG, 0, NULL,
                              &log_size);
        char *build_log = (char *)malloc(log_size + 1);
        if (build_log) {
            clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG,
                                  log_size, build_log, NULL);
            build_log[log_size] = '\0';
            fprintf(stderr, "OpenCL build log:\n%s\n", build_log);
            free(build_log);
        }
        fprintf(stderr, "Error: Could not build OpenCL kernel (%d).\n",
                error);
        goto cleanup;
    }
    kernel = clCreateKernel(program, "sobel", &error);
    if (!kernel || error != CL_SUCCESS) {
        fprintf(stderr, "Error: Could not create OpenCL kernel (%d).\n",
                error);
        goto cleanup;
    }
    input_buffer = clCreateBuffer(context, CL_MEM_READ_ONLY, image_bytes,
                                  NULL, &error);
    if (!input_buffer || error != CL_SUCCESS) {
        fprintf(stderr, "Error: Could not allocate OpenCL input buffer (%d).\n",
                error);
        goto cleanup;
    }
    output_buffer = clCreateBuffer(context, CL_MEM_WRITE_ONLY, image_bytes,
                                   NULL, &error);
    if (!output_buffer || error != CL_SUCCESS) {
        fprintf(stderr, "Error: Could not allocate OpenCL output buffer (%d).\n",
                error);
        goto cleanup;
    }

    error = clSetKernelArg(kernel, 0, sizeof(input_buffer), &input_buffer);
    if (error == CL_SUCCESS)
        error = clSetKernelArg(kernel, 1, sizeof(output_buffer),
                               &output_buffer);
    if (error == CL_SUCCESS)
        error = clSetKernelArg(kernel, 2, sizeof(width), &width);
    if (error == CL_SUCCESS)
        error = clSetKernelArg(kernel, 3, sizeof(height), &height);
    if (error != CL_SUCCESS) {
        fprintf(stderr, "Error: Could not set OpenCL kernel arguments (%d).\n",
                error);
        goto cleanup;
    }

    size_t global_size[2] = {(size_t)height, (size_t)width};
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);
    error = clEnqueueWriteBuffer(queue, input_buffer, CL_TRUE, 0, image_bytes,
                                 input, 0, NULL, NULL);
    if (error == CL_SUCCESS)
        error = clEnqueueWriteBuffer(queue, output_buffer, CL_TRUE, 0,
                                     image_bytes, output, 0, NULL, NULL);
    if (error == CL_SUCCESS)
        error = clEnqueueNDRangeKernel(queue, kernel, 2, NULL, global_size,
                                       NULL, 0, NULL, NULL);
    if (error == CL_SUCCESS)
        error = clEnqueueReadBuffer(queue, output_buffer, CL_TRUE, 0,
                                    image_bytes, output, 0, NULL, NULL);
    if (error == CL_SUCCESS)
        error = clFinish(queue);
    clock_gettime(CLOCK_MONOTONIC, &end);
    if (error != CL_SUCCESS) {
        fprintf(stderr, "Error: OpenCL image processing failed (%d).\n",
                error);
        goto cleanup;
    }
    *elapsed_seconds = (end.tv_sec - start.tv_sec) +
                       (end.tv_nsec - start.tv_nsec) / 1e9;
    success = 1;

cleanup:
    if (output_buffer) clReleaseMemObject(output_buffer);
    if (input_buffer) clReleaseMemObject(input_buffer);
    if (kernel) clReleaseKernel(kernel);
    if (program) clReleaseProgram(program);
    if (queue) clReleaseCommandQueue(queue);
    if (context) clReleaseContext(context);
    return success;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input_image_path>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int width, height, actual_channels;
    printf("Loading color image: %s...\n", argv[1]);
    unsigned char *input = stbi_load(argv[1], &width, &height,
                                     &actual_channels, 3);
    if (!input) {
        fprintf(stderr, "Error: Could not load image file.\n");
        return EXIT_FAILURE;
    }
    if (width < 3 || height < 3) {
        fprintf(stderr, "Error: Image must be at least 3 by 3 pixels.\n");
        stbi_image_free(input);
        return EXIT_FAILURE;
    }

    size_t image_bytes = (size_t)width * (size_t)height * 3;
    unsigned char *output = (unsigned char *)calloc(image_bytes, 1);
    if (!output) {
        fprintf(stderr, "Error: Could not allocate output image.\n");
        stbi_image_free(input);
        return EXIT_FAILURE;
    }

    printf("Running OpenCL Sobel operator...\n");
    double elapsed_seconds;
    if (!run_sobel_opencl(input, output, width, height, image_bytes,
                          &elapsed_seconds)) {
        free(output);
        stbi_image_free(input);
        return EXIT_FAILURE;
    }

    const char *output_path = "output_sobel_opencl.bmp";
    printf("OpenCL processing time (including transfers): %.6f seconds\n",
           elapsed_seconds);
    if (!stbi_write_bmp(output_path, width, height, 3, output)) {
        fprintf(stderr, "Error: Could not save output image.\n");
        free(output);
        stbi_image_free(input);
        return EXIT_FAILURE;
    }
    printf("Saved edge visual to '%s'\n", output_path);

    free(output);
    stbi_image_free(input);
    return EXIT_SUCCESS;
}
