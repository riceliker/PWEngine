# Shot Game Demo
Now let's make a first 3D Game by backend API. It's maybe difficult. But If you understand how does the 3D Game do. It will help you understand the PWEngine backend API.
## It is difficulty?
Yes. Learning the principle of computer graphic is a big challenge. but don't worry. We will tell you all detail about it.
Try to write code by yourselves is a best way to understand the code do. If you want to get all code, see `./library/test/shot_game` 

## How does the 3D Game Render
In the real world, we use three dimension to description the anything. And in virtual world in computer is same too. However, the virtual world in computer is look more simply. Because the mathematicians and computer science engineers should control the limited device to render them. So they design the basic element in this virtual world and it can description any things. That is Mesh. A Mesh is made by so many triangles. and each triangle have so many vertices and lines. That is basic of the virtual world.  
Thanks for calculus, we can create so many small triangles to "integral out" any geometric figure, such as sphere and hook face. That's why a character model have even 20-50k triangles.  
But the good question is how we can show them in the window? The window is two dimension. Yes, use camera. The camera will catch the three dimension world and print on two dimension paper. The game is also too. But the window is not like paper, there are so many pixels. So we need a rasterizer to switch image to pixels.  
The next problem is how to conversion the three dimension mesh in two dimension plane? So we need a conversion matrix. And it will take two conversion ways: Orthogonality and Perspective.
The most fundamental difference between Orthogonality and Perspective is whether the object becomes smaller at a distance.  
$$
M-{Orthogonality}=
\begin{pmatrix}
\frac{2}{r-l} & 0 & 0 & -\frac{r+l}{r-l} \\
0 & \frac{2}{t-b} & 0 & -\frac{t+b}{t-b} \\
0 & 0 & -\frac{1}{f-n} & \frac{f}{f-n} \\
0 & 0 & 0 & 1
\end{pmatrix}
$$
``` C++
Mat4 orthogonality(Vec4<float> box, float near, float far)
{
    Mat4 m = Mat4(1.0f);
    m.rc(0,0) = 2.0f / (y - x);
    m.rc(0,3) = -(y + x) / (y - x);

    m.rc(1,1) = 2.0f / (w - z);
    m.rc(1,3) = -(w + z) / (w - z);

    m.rc(2,2) = 1.0f / (far - near);
    m.rc(2,3) = -near / (far - near);

    m.rc(3,2) = 0.0f;
    m.rc(3,3) = 1.0f;
    return m;
}
```
$$
M-{Perspective} = 
\begin{pmatrix}
\frac{2n}{r-l} & 0 & \frac{r+l}{r-l} & 0 \\
0 & \frac{2n}{t-b} & \frac{t+b}{t-b} & 0 \\
0 & 0 & -\frac{f+n}{f-n} & -\frac{2fn}{f-n} \\
0 & 0 & -1 & 0
\end{pmatrix}
$$
``` C++
Mat4 perspective(float fovY_rad, float aspect, float near, float far)
{
    Mat4 m = Mat4(1.0f);
    float tanHalfFov = tan(fovY_rad / 2);
    m.rc(0,0) = 1 / (tanHalfFov * aspect);
    m.rc(1,1) = 1 / tanHalfFov;
    m.rc(2,2) = far / (far - near);
    m.rc(2,3) = -(far * near) / (far - near);
    m.rc(3,2) = 1;
    m.rc(3,3) = 0;
    return m;
}
```

## What is graphic API?
Any image in screen is render by GPU(CPU can use too. But too slow). GPU is a device and use bus to communicate with CPU. GPU have its own processor and memory. If we want to visit, we should use graphic API and GPU driver program. Graphic API tell developer how can you do and driver will translate send data and control the GPU.
Vulkan is a modern, cross-platform, explicit and high-performance graphic API. PWEngine use it to develop the GPU module.