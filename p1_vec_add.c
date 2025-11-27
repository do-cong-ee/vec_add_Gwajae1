#pragma warning(disable:4996)
//#include "stdafx.h"
#include <CL/cl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK_ERROR(err) \
	if(err != CL_SUCCESS) { \
		printf("[%s:%d] OpenCL error %d\n", __FILE__, __LINE__, err); \
		exit(EXIT_FAILURE); \
	}

char* get_source_code(const char* file_name, size_t* len) {
	char* source_code;
	char buf[2] = "\0";
	int cnt = 0;
	size_t length;
	FILE* file = fopen(file_name, "r");
	if (file == NULL) {
		printf("[%s:%d] Failed to open %s\n", __FILE__, __LINE__, file_name);
		exit(EXIT_FAILURE);
	}
	fseek(file, 0, SEEK_END);
	length = (size_t)ftell(file);
	rewind(file);
	source_code = (char*)malloc(length + 1);
	fread(source_code, length, 1, file);
	for (int i = 0; i < length; i++) {
		buf[0] = source_code[i];
		if (buf[0] == '\n') {
			cnt++;
		}
	}
	source_code[length - cnt] = '\0';
	fclose(file);
	*len = length - cnt;
	return source_code;
}



int main()
{
	cl_uint num_platforms;
	cl_platform_id* platforms;
	cl_uint num_devices;
	cl_device_id* devices;
	cl_device_id device;
	cl_command_queue queues;
	char str[1024];
	cl_device_type device_type;
	size_t max_work_group_size;
	cl_ulong global_mem_size;
	cl_ulong local_mem_size;
	cl_ulong max_mem_alloc_size;
	cl_uint p, d;
	cl_int err;
	cl_context context;
	cl_program program;
	const char* source_code = "  ";
	size_t source_size = strlen(source_code);
	char* kernel_source;
	size_t kernel_source_size;
	cl_kernel kernel_vec_add;
	cl_mem buffer1, buffer2, buffer3;
	int* A, * B, * C, * D;


	err = clGetPlatformIDs(0, NULL, &num_platforms);
	CHECK_ERROR(err);

	platforms = (cl_platform_id*)malloc(sizeof(cl_platform_id) * num_platforms);
	err = clGetPlatformIDs(num_platforms, platforms, NULL);
	CHECK_ERROR(err);


	err = clGetDeviceIDs(platforms[0], CL_DEVICE_TYPE_GPU, 1, &device, NULL);
	CHECK_ERROR(err);

	context = clCreateContext(NULL, 1, &device, NULL, NULL, &err);
	CHECK_ERROR(err);

	queues = clCreateCommandQueue(context, device, 0, &err);
	CHECK_ERROR(err);

	kernel_source = get_source_code("kernel.cl", &kernel_source_size);
	program = clCreateProgramWithSource(context, 1, (const char**)&kernel_source,
		&kernel_source_size, &err);
	CHECK_ERROR(err);

	err = clBuildProgram(program, 1, &device, "", NULL, NULL);
	CHECK_ERROR(err);

	kernel_vec_add = clCreateKernel(program, "vec_add", &err);
	CHECK_ERROR(err);


	A = (int*)malloc(sizeof(int) * 16384);
	B = (int*)malloc(sizeof(int) * 16384);
	C = (int*)malloc(sizeof(int) * 16384);
	D = (int*)malloc(sizeof(int) * 16384);

	for (int i = 0; i < 16384; i++) {
		A[i] = rand() % 100;
		B[i] = rand() % 100;
	}

	// buffer     (1-3)
	buffer1 = clCreateBuffer(context, CL_MEM_READ_WRITE | CL_MEM_COPY_HOST_PTR, sizeof(int) * 16384, A, &err);
	CHECK_ERROR(err);

	buffer2 = clCreateBuffer(context, CL_MEM_READ_WRITE | CL_MEM_COPY_HOST_PTR, sizeof(int) * 16384, B, &err);
	CHECK_ERROR(err);

	buffer3 = clCreateBuffer(context, CL_MEM_READ_WRITE, sizeof(int) * 16384, NULL, &err);
	CHECK_ERROR(err);

	// buffer write(a, b)
	err = clEnqueueWriteBuffer(queues, buffer1, CL_TRUE, 0, sizeof(int) * 16384, A, 0, NULL, NULL);
	CHECK_ERROR(err);

	err = clEnqueueWriteBuffer(queues, buffer2, CL_TRUE, 0, sizeof(int) * 16384, B, 0, NULL, NULL);
	CHECK_ERROR(err);

	// clkernelArguments     
	err = clSetKernelArg(kernel_vec_add, 0, sizeof(cl_mem), (void*)&buffer1);
	CHECK_ERROR(err);

	err = clSetKernelArg(kernel_vec_add, 1, sizeof(cl_mem), (void*)&buffer2);
	CHECK_ERROR(err);

	err = clSetKernelArg(kernel_vec_add, 2, sizeof(cl_mem), (void*)&buffer3);
	CHECK_ERROR(err);

	// buffer read(c)
	size_t global_work_size[1] = { 16384 };
	err = clEnqueueNDRangeKernel(queues, kernel_vec_add, 1, NULL, global_work_size, NULL, 0, NULL, NULL);
	CHECK_ERROR(err);
	err = clEnqueueReadBuffer(queues, buffer3, CL_TRUE, 0, sizeof(int) * 16384, C, 0, NULL, NULL);
	CHECK_ERROR(err);

	/*CPU code*/
	for (int i = 0; i < 16384; i++) {
		D[i] = A[i] + B[i];
	}

	int flag = 1;
	for (int i = 0; i < 16384; i++) {
		if (C[i] != D[i]) flag = 0;
	}

	if (flag) printf("Correct!\n");
	else printf("Wrong!\n");


	return 0;
}
