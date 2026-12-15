#include <cuda_runtime.h>

#include <stdio.h>
#include <stdlib.h>
#include <chrono>
#include <math.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

__global__ void sobel_kernel(const unsigned char *input,
                             unsigned char *output, int width, int height)
{
    int row = blockIdx.y * blockDim.y + threadIdx.y;
    int col = blockIdx.x * blockDim.x + threadIdx.x;
    if (row <= 0 || row >= height - 1 || col <= 0 || col >= width - 1)
        return;

    const int gx[3][3] = {
        {-1, 0, 1},
        {-2, 0, 2},
        {-1, 0, 1}
    };
    const int gy[3][3] = {
        {-1, -2, -1},
        { 0,  0,  0},
        { 1,  2,  1}
    };

    for (int channel = 0; channel < 3; ++channel) {
        float sum_x = 0.0f;
        float sum_y = 0.0f;
        for (int ky = -1; ky <= 1; ++ky) {
            for (int kx = -1; kx <= 1; ++kx) {
                size_t pixel =
                    ((size_t)(row + ky) * (size_t)width + (size_t)(col + kx))
                    * 3 + (size_t)channel;
                float value = static_cast<float>(input[pixel]);
                sum_x += value * gx[ky + 1][kx + 1];
                sum_y += value * gy[ky + 1][kx + 1];
            }
        }
        float magnitude = 2.0f * sqrtf(sum_x * sum_x + sum_y * sum_y);
        if (magnitude > 255.0f)
            magnitude = 255.0f;
        size_t output_index =
            ((size_t)row * (size_t)width + (size_t)col) * 3 + channel;
        output[output_index] = static_cast<unsigned char>(magnitude);
    }
}

static bool run_sobel_cuda(const unsigned char *input, unsigned char *output,
                           int width, int height, size_t image_bytes,
                           double *elapsed_seconds)
{
    unsigned char *device_input = nullptr;
    unsigned char *device_output = nullptr;
    cudaError_t error = cudaMalloc((void **)&device_input, image_bytes);
    if (error != cudaSuccess) {
        fprintf(stderr, "Error: CUDA input allocation failed: %s\n",
                cudaGetErrorString(error));
        return false;
    }
    error = cudaMalloc((void **)&device_output, image_bytes);
    if (error != cudaSuccess) {
        fprintf(stderr, "Error: CUDA output allocation failed: %s\n",
                cudaGetErrorString(error));
        cudaFree(device_input);
        return false;
    }

    dim3 threads_per_block(16, 16);
    dim3 blocks((width + threads_per_block.x - 1) / threads_per_block.x,
                (height + threads_per_block.y - 1) / threads_per_block.y);

    auto start = std::chrono::steady_clock::now();
    error = cudaMemcpy(device_input, input, image_bytes,
                       cudaMemcpyHostToDevice);
    if (error == cudaSuccess)
        error = cudaMemcpy(device_output, output, image_bytes,
                           cudaMemcpyHostToDevice);
    if (error == cudaSuccess) {
        sobel_kernel<<<blocks, threads_per_block>>>(
            device_input, device_output, width, height);
        error = cudaGetLastError();
    }
    if (error == cudaSuccess)
        error = cudaDeviceSynchronize();
    if (error == cudaSuccess)
        error = cudaMemcpy(output, device_output, image_bytes,
                           cudaMemcpyDeviceToHost);
    auto end = std::chrono::steady_clock::now();

    cudaError_t output_free_error = cudaFree(device_output);
    cudaError_t input_free_error = cudaFree(device_input);
    if (error != cudaSuccess) {
        fprintf(stderr, "Error: CUDA image processing failed: %s\n",
                cudaGetErrorString(error));
        return false;
    }
    if (output_free_error != cudaSuccess || input_free_error != cudaSuccess) {
        cudaError_t free_error = output_free_error != cudaSuccess
                                     ? output_free_error : input_free_error;
        fprintf(stderr, "Error: CUDA buffer release failed: %s\n",
                cudaGetErrorString(free_error));
        return false;
    }
    *elapsed_seconds =
        std::chrono::duration<double>(end - start).count();
    return true;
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

    int device_count = 0;
    cudaError_t error = cudaGetDeviceCount(&device_count);
    if (error != cudaSuccess || device_count == 0) {
        fprintf(stderr, "Error: No usable CUDA device: %s\n",
                error == cudaSuccess ? "no devices found"
                                     : cudaGetErrorString(error));
        free(output);
        stbi_image_free(input);
        return EXIT_FAILURE;
    }

    printf("Running CUDA Sobel operator...\n");
    double elapsed_seconds;
    if (!run_sobel_cuda(input, output, width, height, image_bytes,
                        &elapsed_seconds)) {
        free(output);
        stbi_image_free(input);
        return EXIT_FAILURE;
    }

    const char *output_path = "output_sobel_cuda.bmp";
    printf("CUDA processing time (including transfers): %.6f seconds\n",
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
