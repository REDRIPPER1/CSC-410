CSC 410 - Assignment 5
Heterogeneous Computing: OpenCL and CUDA

ASSIGNMENT OVERVIEW

Task 1: Convert the Midterm Part 2 Sobel Edge Detection program to run in
parallel using OpenCL and CUDA.

Task 2: Benchmark the sequential, OpenCL, and CUDA implementations using
the same input image and record their execution times.


PROJECT FILES

sobel.c              Sequential, Pthreads, and OpenMP Sobel implementations.
sobel_opencl.c       OpenCL Sobel implementation.
sobel_cudo.cu        CUDA Sobel implementation; compile with nvcc.
stb_image.h          Image loading helper.
stb_image_write.h    Image writing helper.
NGGYU.jpg            Sample input image.
NGGYU2.jpg           Sample input image.


BUILD AND RUN

Run these commands from the A5 project directory. Use the same image for all
three versions when comparing their timings.

Sequential:

    gcc -O2 -DSOBEL_SEQUENTIAL sobel.c -lm -o sobel_seq
    ./sobel_seq NGGYU2.jpg

OpenCL:

On Ubuntu/WSL, install the OpenCL development files and a runtime. POCL
provides an OpenCL CPU runtime:

    sudo apt update
    sudo apt install -y ocl-icd-opencl-dev pocl-opencl-icd clinfo
    clinfo -l
    gcc -O2 sobel_opencl.c -lOpenCL -lm -o sobel_opencl
    ./sobel_opencl NGGYU2.jpg

For GPU execution, an OpenCL GPU device and its vendor-provided runtime must
be available. POCL runs on the CPU, not the GPU.

CUDA:

Compile and run the CUDA source with NVIDIA's CUDA compiler:

    nvcc -O2 sobel_cudo.cu -o sobel_cuda
    ./sobel_cuda NGGYU2.jpg

CUDA requires a CUDA-capable NVIDIA GPU and a working CUDA driver/runtime.
The program must run in an environment where the GPU is visible to CUDA.
For WSL, the Windows NVIDIA driver must expose the GPU to WSL. Without an
available CUDA GPU, the program reports that no CUDA-capable device was
detected. So use of Colab is neede.


OUTPUT AND TIMING

Each program writes a BMP edge image:

    Sequential: output_sobel_sequential.bmp
    OpenCL:     output_sobel_opencl.bmp
    CUDA:       output_sobel_cuda.bmp

Image loading and saving are excluded from the reported times. The OpenCL
and CUDA timings include image transfers to and from the device. OpenCL
context/program setup and CUDA device-buffer allocation are outside those
timed sections, so note this when discussing timing comparisons.

