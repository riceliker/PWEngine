# Create your window
We make sure you are ready the environment of PWEngine. let's start.
## Create Your Window
Without window. we can not display our render result. That's code will create WindowManager. It will control all windows. 
The window manager will not blocked main thread. So we should write a loop and then we can control the main thread.
``` C++
int main()
{
    PWEngine::LogSystem log(true);

    // Next Insert Here

    PWEngine::Window::WindowManager window_manager(&log);
    while (!window_manager.isExit()) 
    {
        window_manager.update();
    }
    window_manager.exit();
    exit(0);
}
```
However, Just only a Windows is not enough. We should render something. The GPUInstance is the root of rendering. And we should write a struct about Instance.
The first param in struct is `is_debug`. If you want to released, closed it. But now we are developing it. write `true`. The next param in struct is `application_name`. And the final param is `application_version`.
``` C++
...
PWEngine::GPU::GPUInstanceInfo instance_info = {
    true, "Shot Game", {1, 0, 0}
};
PWEngine::GPU::GPUInstance gpu_instance(nullptr, instance_info);
// Next Insert Here
...
```
Now, We should create a window and sent to window manager. But first, we should create your own windows. Let's try to extends WindowContext.
```C++
struct MyTask : public PWEngine::GPU::WindowContext
{
    MyTask(PWEngine::Window::WindowManager* manager, PWEngine::GPU::GPUInstance* instance) : PWEngine::GPU::WindowContext(manager, instance, 3)
    {}
};
```

``` C++
auto process = std::make_unique<MyTask>(&window_manager, &gpu_instance, &audio_instance);
process->setWindowTitle("Shot Game Window");
auto [image, err] = PWEngine::TGA::TgaFile("./assets/icon.tga");
process->setWindowIcon(image.get());
process->setWindowResolution({1280, 720});

window_manager.createWindowProcess("main", std::move(process));
    window_manager.launchWindowProcess("main");
```
## Create GPU Instance
The root of render is GPUInstance. Any GPU Instance will must create from it.
But the first we should create log system. It will output the error in PWEngine
``` C++
int main()
{
    

    PWEngine::GPU::GPUInstanceInfo instance_info = {
        false, "Shot Game", {1, 0, 0}
    };
    PWEngine::GPU::GPUInstance gpu_instance(nullptr, instance_info);

    
}
```