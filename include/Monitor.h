#ifndef _MONITOR_H
#define _MONITOR_H

#include <glad/glad.h>

#include <chrono>
#include <string>
#include <vector>

class Monitor
{
public:
    explicit Monitor(unsigned int measureFrames = 1000);
    ~Monitor();

    void AddObject(const std::string& name);
    void Enable();
    void Disbale();
    void Start(const std::string& name);
    void End(const std::string& name);
    void NextFrame();

private:
    struct Query
    {
        GLuint id = 0;
        bool pending = false;
    };

    bool work = true;
    static const unsigned int queryCount = 8;
    std::vector<std::string> objectNames;
    std::vector<double> cpuTimes;
    std::vector<double> gpuTimes;
    std::vector<unsigned int> cpuSamples;
    std::vector<unsigned int> gpuSamples;
    std::vector<std::chrono::high_resolution_clock::time_point> startTimes;
    std::vector<int> activeQueries;
    std::vector<std::vector<Query>> queries;
    unsigned int frameCount;
    unsigned int measureFrames;

    int FindObject(const std::string& name) const;
    void CollectGpuResults(bool waitForResults);
    void PrintResults();
};

#endif
