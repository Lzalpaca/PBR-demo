#include "ComputeGL.h"

PFNGLDISPATCHCOMPUTEPROC glad_glDispatchCompute = nullptr;
PFNGLMEMORYBARRIERPROC glad_glMemoryBarrier = nullptr;

void LoadComputeGLFunctions(GLADloadproc load)
{
    glad_glDispatchCompute = (PFNGLDISPATCHCOMPUTEPROC)load("glDispatchCompute");
    glad_glMemoryBarrier = (PFNGLMEMORYBARRIERPROC)load("glMemoryBarrier");
}
