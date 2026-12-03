g++ -std=c++1z -O3 -Iinclude src/main.cpp src/GameObject.cpp src/Scene.cpp src/BruteForceDetector.cpp src/UniformGridDetector.cpp src/QuadTreeDetector.cpp src/SweepAndPruneDetector.cpp src/Benchmark.cpp src/WorkloadGenerator.cpp -o CollisionSim.exe
if ($LASTEXITCODE -eq 0) {
    .\CollisionSim.exe --batch
    if ($LASTEXITCODE -eq 0) {
        python analysis/analyze.py
    }
} else {
    Write-Error "Compilation failed"
}
