#define WIN32_LEAN_AND_MEAN
#pragma warning(push, 0)
#include <windows.h>
#pragma warning(pop)

#pragma comment(lib, "user32.lib")

bool running = true;

#define AssertOK(hr) do { if (FAILED(hr)) { __debugbreak(); } } while (0)

LRESULT CALLBACK window_proc(HWND window_handle, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message) 
	{
		case WM_DESTROY:
		{
			running = false;;
			return 0;
		}
		case WM_CLOSE:
		{	
			running = false;;
			return 0;
		}
		case WM_KEYDOWN:
		{
			if (wparam == VK_ESCAPE)
			{
				running = false;
			}
			return 0;
		} 
		default: 
		{
			return DefWindowProc(window_handle, message, wparam, lparam);
		}
	}	
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE prev_instance, LPSTR cmd, int show_cmd)
{	
	WNDCLASSEXA window_class = {};
	window_class.cbSize = sizeof(window_class);
	window_class.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
	window_class.lpfnWndProc = window_proc;
	window_class.hInstance = instance;
	window_class.lpszClassName = "Model Viewer";

	RegisterClassEx(&window_class);

	HWND window_handle = CreateWindowExA(
			WS_EX_OVERLAPPEDWINDOW,
			"Model Viewer", "Model Viewer Test",
			WS_OVERLAPPEDWINDOW,
			CW_USEDEFAULT, CW_USEDEFAULT,
			CW_USEDEFAULT, CW_USEDEFAULT,
			0, 
			0,
			instance, 
			0
		);

	ShowWindow(window_handle, show_cmd);	

	MSG message = {};
	while (running) 
	{
		while (PeekMessageA(&message, window_handle, 0, 0, PM_REMOVE)) {
			TranslateMessage(&message);
			DispatchMessage(&message);

			if (message.message == WM_QUIT) {
				running = false;
				continue;
			}
		}
	}

	return 0;
}


