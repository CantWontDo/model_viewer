#define WIN32_LEAN_AND_MEAN
#pragma warning(push, 0)
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <d3dcompiler.h>
#pragma warning(pop)

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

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

	RECT client_rect = {};
	GetClientRect(window_handle, &client_rect);

	int client_width = client_rect.right;
	int client_height = client_rect.bottom;

	DXGI_SWAP_CHAIN_DESC swapchain_desc = {};

	swapchain_desc.BufferDesc.RefreshRate = {60, 1};
	swapchain_desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapchain_desc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_PROGRESSIVE;
	swapchain_desc.BufferDesc.Scaling = DXGI_MODE_SCALING_CENTERED;

	swapchain_desc.SampleDesc.Count = 1;
	swapchain_desc.SampleDesc.Quality = 0;

	swapchain_desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapchain_desc.BufferCount = 2;

	swapchain_desc.OutputWindow = window_handle;
	swapchain_desc.Windowed = true;

	swapchain_desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

	D3D_FEATURE_LEVEL feature_levels[] =
    {
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0
    };
    
    HRESULT ok = {};

    IDXGISwapChain* swapchain = {};
    ID3D11Device* device = {};
    ID3D11DeviceContext* device_context = {};
	ok = D3D11CreateDeviceAndSwapChain(0, D3D_DRIVER_TYPE_HARDWARE, 0, D3D11_CREATE_DEVICE_DEBUG, feature_levels, 2, D3D11_SDK_VERSION,
		&swapchain_desc, &swapchain, &device, 0, &device_context);
	AssertOK(ok);

	ID3D11Texture2D* backbuffer = {};
	ok = swapchain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backbuffer);
	AssertOK(ok);

	ID3D11RenderTargetView* rt_view = {};
	ok = device->CreateRenderTargetView(backbuffer, 0, &rt_view);
	AssertOK(ok);

	D3D11_TEXTURE2D_DESC ds_buffer_desc = {};
	ds_buffer_desc.Width = (UINT)client_width;
	ds_buffer_desc.Height = (UINT)client_height;
	ds_buffer_desc.Format = DXGI_FORMAT_D32_FLOAT;
	ds_buffer_desc.SampleDesc.Count = 1;
	ds_buffer_desc.SampleDesc.Quality = 0;
	ds_buffer_desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
	ds_buffer_desc.MipLevels = 1;
	ds_buffer_desc.ArraySize = 1;


	ID3D11Texture2D* ds_buffer = {};
	ok = device->CreateTexture2D(&ds_buffer_desc, 0, &ds_buffer);
	AssertOK(ok);


	ID3D11DepthStencilView* ds_view = {};
	ok = device->CreateDepthStencilView(ds_buffer, 0, &ds_view);
	AssertOK(ok);

	ID3D11DepthStencilState* ds_state = {};
	D3D11_DEPTH_STENCIL_DESC ds_state_desc = {};
	ds_state_desc.DepthEnable = true;
	ds_state_desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
	ds_state_desc.DepthFunc = D3D11_COMPARISON_LESS;
	ds_state_desc.StencilEnable = false;
	ok = device->CreateDepthStencilState(&ds_state_desc, &ds_state);
	AssertOK(ok);

	ID3D11RasterizerState* rasterizer_state = {};
	D3D11_RASTERIZER_DESC rasterizer_desc = {};
	rasterizer_desc.FillMode = D3D11_FILL_SOLID;
	// test this later
	rasterizer_desc.CullMode = D3D11_CULL_NONE; 
	rasterizer_desc.FrontCounterClockwise = false;
	rasterizer_desc.DepthClipEnable = true;
	rasterizer_desc.ScissorEnable = false;
	ok = device->CreateRasterizerState(&rasterizer_desc, &rasterizer_state);
	AssertOK(ok);

	D3D11_VIEWPORT viewport = {};
	viewport.Width = (FLOAT)client_width;
	viewport.Height = (FLOAT)client_height;
	viewport.MinDepth = 0;
	viewport.MaxDepth = 1;

	ShowWindow(window_handle, show_cmd);	

	const FLOAT clear_col[4] = {0.529f, 0.808f, 0.922f, 1.0f};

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

			device_context->ClearRenderTargetView(rt_view, clear_col);
			device_context->ClearDepthStencilView(ds_view, D3D11_CLEAR_DEPTH, 1.0f, 0);

			swapchain->Present(1, 0);
		}
	}

	return 0;
}


