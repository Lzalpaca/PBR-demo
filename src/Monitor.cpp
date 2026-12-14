#include "Monitor.h"

#include <iostream>

Monitor::Monitor(unsigned int measureFrames)
    : frameCount(0), measureFrames(measureFrames)
{
}

Monitor::~Monitor()
{
    for (std::vector<Query>& objectQueries : queries)
    {
        for (Query& query : objectQueries)
        {
            if (query.id != 0)
                glDeleteQueries(1, &query.id);
        }
    }
}

void Monitor::AddObject(const std::string& name)
{
    if (FindObject(name) >= 0) return;

    objectNames.push_back(name);
    cpuTimes.push_back(0.0);
    gpuTimes.push_back(0.0);
    cpuSamples.push_back(0);
    gpuSamples.push_back(0);
    startTimes.push_back(std::chrono::high_resolution_clock::time_point());
    activeQueries.push_back(-1);
    queries.emplace_back(queryCount);

    std::vector<GLuint> queryIds(queryCount);
    glGenQueries(queryCount, queryIds.data());
    for (unsigned int i = 0; i < queryCount; ++i)
        queries.back()[i].id = queryIds[i];
}

int Monitor::FindObject(const std::string& name) const
{
    for (unsigned int i = 0; i < objectNames.size(); ++i)
    {
        if (objectNames[i] == name)
            return static_cast<int>(i);
    }
    return -1;
}

void Monitor::Enable()
{
    work = true;
}

void Monitor::Disbale()
{
    work = false;
}

void Monitor::Start(const std::string& name)
{
    if (!work) return;

    int object = FindObject(name);
    if (object < 0)
        return;

    startTimes[object] = std::chrono::high_resolution_clock::now();
    for (unsigned int i = 0; i < queryCount; ++i)
    {
        Query& query = queries[object][i];
        if (query.pending)
        {
            GLint available = GL_FALSE;
            glGetQueryObjectiv(query.id, GL_QUERY_RESULT_AVAILABLE, &available);
            if (!available)
                continue;

            GLuint64 elapsed = 0;
            glGetQueryObjectui64v(query.id, GL_QUERY_RESULT, &elapsed);
            gpuTimes[object] += static_cast<double>(elapsed) / 1000000.0;
            gpuSamples[object]++;
            query.pending = false;
        }

        if (!query.pending && activeQueries[object] < 0)
        {
            activeQueries[object] = static_cast<int>(i);
            glBeginQuery(GL_TIME_ELAPSED, query.id);
            return;
        }
    }
}

void Monitor::End(const std::string& name)
{
    if (!work) return;
    
    int object = FindObject(name);
    if (object < 0)
        return;

    std::chrono::high_resolution_clock::time_point endTime = std::chrono::high_resolution_clock::now();
    cpuTimes[object] += std::chrono::duration<double, std::milli>(endTime - startTimes[object]).count();
    cpuSamples[object]++;

    if (activeQueries[object] >= 0)
    {
        queries[object][activeQueries[object]].pending = true;
        glEndQuery(GL_TIME_ELAPSED);
        activeQueries[object] = -1;
    }
}

void Monitor::CollectGpuResults(bool waitForResults)
{
    for (unsigned int object = 0; object < queries.size(); ++object)
    {
        for (Query& query : queries[object])
        {
            if (!query.pending)
                continue;

            GLint available = GL_FALSE;
            glGetQueryObjectiv(query.id, GL_QUERY_RESULT_AVAILABLE, &available);
            if (!available && !waitForResults)
                continue;

            GLuint64 elapsed = 0;
            glGetQueryObjectui64v(query.id, GL_QUERY_RESULT, &elapsed);
            gpuTimes[object] += static_cast<double>(elapsed) / 1000000.0;
            gpuSamples[object]++;
            query.pending = false;
        }
    }
}

void Monitor::PrintResults()
{
    CollectGpuResults(true);
    std::cout << "\nPerformance average over " << frameCount << " frames:\n";
    for (unsigned int i = 0; i < objectNames.size(); ++i)
    {
        double cpuAverage = cpuSamples[i] == 0 ? 0.0 : cpuTimes[i] / cpuSamples[i];
        double gpuAverage = gpuSamples[i] == 0 ? 0.0 : gpuTimes[i] / gpuSamples[i];
        std::cout << "  " << objectNames[i]
                  << ": CPU " << cpuAverage << " ms"
                  << ", GPU " << gpuAverage << " ms"
                  << " (GPU samples " << gpuSamples[i] << ")\n";
    }
}

void Monitor::NextFrame()
{
    if (!work) return;
    
    CollectGpuResults(false);
    frameCount++;
    if (frameCount < measureFrames)
        return;

    PrintResults();
    frameCount = 0;
    for (unsigned int i = 0; i < objectNames.size(); ++i)
    {
        cpuTimes[i] = 0.0;
        gpuTimes[i] = 0.0;
        cpuSamples[i] = 0;
        gpuSamples[i] = 0;
    }
}
