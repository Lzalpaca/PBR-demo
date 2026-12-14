#ifndef _COMPUTE_GL_H
#define _COMPUTE_GL_H

#include <glad/glad.h>

#ifndef GL_COMPUTE_SHADER
#define GL_COMPUTE_SHADER 0x91B9
#endif
#ifndef GL_SHADER_STORAGE_BUFFER
#define GL_SHADER_STORAGE_BUFFER 0x90D2
#endif
#ifndef GL_SHADER_STORAGE_BARRIER_BIT
#define GL_SHADER_STORAGE_BARRIER_BIT 0x2000
#endif

typedef void (APIENTRYP PFNGLDISPATCHCOMPUTEPROC)(GLuint num_groups_x, GLuint num_groups_y, GLuint num_groups_z);
typedef void (APIENTRYP PFNGLMEMORYBARRIERPROC)(GLbitfield barriers);

extern PFNGLDISPATCHCOMPUTEPROC glad_glDispatchCompute;
extern PFNGLMEMORYBARRIERPROC glad_glMemoryBarrier;

#define glDispatchCompute glad_glDispatchCompute
#define glMemoryBarrier glad_glMemoryBarrier

void LoadComputeGLFunctions(GLADloadproc load);

#endif
