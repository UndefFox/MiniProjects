# Implementation

Most attention was put into the Compute class. It's a Vulkan-based compute execution unit that runs as many simulations in parallel as possible. The shader was done in pure GLSL to be compatible with any GPU without being locked into Nvidia. Most of the class is very mundane Vulkan stuff, so I won't focus on it.

### Dispatch flow
The core of everything: the compute shader. We run a specific amount of threads depending on the total number of simulations needed, and each one tries to acquire its own piece of work with soft atomics. During this process, we check if we have storage resources for it and whether it's needed at all. Once the worker has claimed a simulation buffer for itself, it goes into the simulation loop. If the simulation ends prematurely because it runs out of the step limit (mostly for trivial cases), we save the simulation buffer ID in the queue for the CPU to process and go to step one. If we do run out of the step limit, we save the state and continue from where we left off upon the next dispatch.

### Architecture choice
The reasoning behind this approach was: to utilize the GPU fully, we can't have workers be missing in groups. A lot of simulations are trivial, so until the GPU is saturated, a lot of runs will have dead threads. We just allow the same threads to run several simulations. This approach makes sure that all groups are as utilized as possible.

### The rest
The code outside the Compute class was made to be simply okay because it wasn't the main focus. The raw image records the results by drawing lines for each step and then counting how many simulations passed each point. That allows us to preserve the full dynamic range for further processing. Then we apply Gaussian blur to fix lines being too small (they're drawn in a single pixel) and project the dynamic range via a parametric sigmoid to visualize the density of lines much better.

### ETC calculation
The ETC is calculated with this approach: the simulation completion graph has a pattern of a fading pulse of natural distribution shape. Approximately, we can look at it like a fading oscillation, basically a fading cosine. That function has an exponent form of the upper bound, which we calculate using three consecutive peaks of waves. Using that, we approximate the steady rate of completion and divide the total count by it to estimate the ETC. (Read *Thoughts* for details.)


# Results

This is an example of what results we get for each value after running 1,000,000 simulations (RTX 3070, settings same as in repo):

```
Starting the execution.
Batch: 1000000/1000000 | 01:08:55 / ~25:27:46
Simulation finsihed in: 01:08:55
Enter peak value for graph (leave empty to exit)
 (current: 13351): 1000
 
Enter peak value for graph (leave empty to exit)
 (current: 1000): 
 
Process exited with code: 0.
```

<br>

![](docs/graph.png)

### Anecdotal comparison

Render for 10 seconds:

- raw Python: ~40 minutes for 1 (non-trivial)

- C++ with 6 threads (not heavily optimized): 6 minutes for 100, ~400x faster

- GPU: 50 minutes for 1,000,000, ~1800x faster


# Thoughts

### Shader optimization
The hardest part was obviously the shader... The orchestration code doesn't take nearly as many resources as I'd assumed, despite organizing like 40,000 workers on my GPU. But such a small piece wouldn't compare to 8,000,000 computed steps. I had to figure out how to do GPU profiling and read the report to actually properly iron out the hot spots. Initially, the shader was waaay slower, and the first issue was just badly placed ifs. After changing where we compute some checks and nesting some of them to reduce the branching, I've cut like 40% of the runtime. Next were issues with using doubles... The x64 cost compared to floats did show quite a lot. I had to pull out a uint64_t, limit it to store up to 1-ish values, and use it as a 19-number precision fixed-point accumulator. The current approach does introduce more noise than actually using doubles and such, but I'd rather have slight randomness at e-18 than a stuck accumulator. The last point was the event chooser, which was first made as a basic if/else stack. It caused tons of branching and had a lot of time wasted in WAIT. After streamlining it to the current first-bit approach, the time spent there went from 27% to 16%.

### Overall design
The design itself is kinda bad, ngl, or more accurately, lacks polish. If the simulation crashes after an hour (;-;), you'll have to start over. Adding a proper backup would either be a massive work of saving the state of GPU workers constantly or introducing a whole *save point* mechanic. I did think about programmatically and heuristically finding the best params, but most of the stuff I wanted to use was brand/driver/system/god knows what specific, so yep, manually lowering the step count it is. Also, a lot of trouble comes from keeping things consistent, like when dealing with transferring data from CPU to GPU and back. Probably need to figure out a better code style that would prevent these errors without performance loss. + I could've added some basic Qt frontend to easily change render params, but this project already took too much of my limited time, so ship it/

### The ETC digress
The ETC function is... basically useless. While it was fun to figure out a more mathematical and close-to-the-nature-of-the-problem idea, the approach is waaay too sensitive to any kind of noise and inaccuracy. I've implemented it as a little nice touch, thinking it would be easy and reliable, but now it's just here for the sake of learning. Next time, I'll probably experiment with some real samples of the time steps somewhere in, like, Python and see how stable the approximation function is before actually implementing it.

### Graph rendering
And lastly, the graphs. I've used the basic raw counter format to give maximum flexibility in how to actually render it. Simply layering alpha over and over a spot wouldn't always work well, since in the graph above we have the most dense spot with like 10,000 lines. If we draw each line with a = 0.0001... any outliers would be simply invisible. Hence, we use a sigmoid to map the raw count into RGB, and some blurring to make sure the spread is more even.


### Points of interest

- src/compute/shaders/model.comp - The shader that does all the work.
- src/rawiamge.h - The raw image that was used to store the results of all simulations.
