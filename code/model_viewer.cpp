#define WIN32_LEAN_AND_MEAN
#pragma warning(push, 0)
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include "terrain_vs.h"
#include "terrain_ps.h"
#include <DirectXMath.h>
#include <shellapi.h>
using namespace DirectX; // all the math types are prefixed with this and annoying to type

#include <fstream>
#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#pragma warning(pop)

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "shell32.lib")

bool running = true;

#define AssertOK(hr) do { if (FAILED(hr)) { __debugbreak(); } } while (0)

struct Vertex_PosColor
{
	XMFLOAT3 pos;
	XMFLOAT3 col;
};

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

std::vector<XMFLOAT3> pos_vertices;
std::vector<XMFLOAT3> normals;
std::vector<Vertex_PosColor> obj_data;

void parse_face_vertex(std::string vertex)
{
	// ignore all texture indices
	size_t slash_pos = vertex.find("/");
	size_t double_slash_pos = vertex.find("//");

	int position = 0;
	int normal = 0;
	if (double_slash_pos != std::string::npos)
	{
		size_t start = 0;
		size_t end = double_slash_pos;
		position = std::stoi(vertex.substr(start, end - start));

		start = end + 2;
		normal = std::stoi(vertex.substr(start));
	}
	else 
	{
		size_t start = 0;
		size_t end = slash_pos;
		position = std::stoi(vertex.substr(start, end - start));

		vertex = vertex.substr(end + 1);

		start = vertex.find("/") + 1;
		normal = std::stoi(vertex.substr(start));
	}

	// basic support for negative indexing 
	// .obj uses 1-based indexing when positive so I need to convert to 0-based indexing.

	if (position < 0)
	{
		position = (int)pos_vertices.size() + position;
	}
	else 
	{
		position--;
	}

	if (normal < 0)
	{
		normal = (int)normals.size() + normal;
	}
	else 
	{
		normal--;
	}

	obj_data.push_back({pos_vertices.at((size_t)position), normals.at((size_t)normal)});	
}

// how much to move model back so it fills up a good amount of screen
float max_y = FLT_MIN;
float min_y = FLT_MAX;

int WINAPI WinMain(HINSTANCE instance, HINSTANCE prev_instance, LPSTR cmd, int show_cmd)
{	
	int args_num = 0;
	LPWSTR* args = CommandLineToArgvW(GetCommandLineW(), &args_num);
	bool wireframe = false;

	if (args_num != 3)
	{
		printf("Wrong amount of arguments.\n");
		printf("Usage: model_viewer *.obj wireframe(true/false)\n");
		return 0;
	}
	else 
	{	
		// the args are wide strings for some reason.
		std::wstring arg2 = std::wstring(args[2]);
		if (arg2 == L"true")
		{
			wireframe = true;
		}
		std::ifstream obj(args[1]);

		if (!obj.is_open())
		{
			printf("Couldn't open %ls\n", args[1]);
			return 0;
		}	

		std::string line = "";
		// is the line a position, normal, texture vertex, or a face?

		while (std::getline(obj, line))
		{
			
			std::istringstream line_data(line);
			std::string type = "";
			line_data >> type;
			// I'm ignoring texture coordinates ("vt") since I'll be coloring based on normals anyway.
			// geometric vertex
			if (type == "v")
			{
				float x = 0;
				float y = 0;
				float z = 0;

				line_data >> x >> y >> z;
				if (y > max_y)
				{
					max_y = y;
				}
				else if (y < min_y)
				{
					min_y = y;
				}
				XMFLOAT3 vertex = {x, y, z};
				pos_vertices.push_back(vertex);
			}
			// vertex normals
			else if (type == "vn")
			{
				float x = 0;
				float y = 0;
				float z = 0;

				line_data >> x >> y >> z;\
				XMFLOAT3 normal = {x, y, z};
				normals.push_back(normal);	
			}
			// face
			else if (type == "f")
			{
				std::string vertex = "";
				line_data >> vertex;
				parse_face_vertex(vertex);
				line_data >> vertex;
				parse_face_vertex(vertex);
				line_data >> vertex;
				parse_face_vertex(vertex);
			}
		}
	}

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
	if (wireframe)
	{
		rasterizer_desc.FillMode = D3D11_FILL_WIREFRAME;
	}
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

	ID3D11VertexShader* vertex_shader = {};
	ok = device->CreateVertexShader(terrain_vs_array, sizeof(terrain_vs_array), 0, &vertex_shader);
	AssertOK(ok);

	ID3D11PixelShader* pixel_shader = {};
	ok = device->CreatePixelShader(terrain_ps_array, sizeof(terrain_ps_array), 0, &pixel_shader);
	AssertOK(ok);

	D3D11_BUFFER_DESC vertex_buffer_desc = {};
	vertex_buffer_desc.Usage = D3D11_USAGE_DEFAULT;
	vertex_buffer_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	vertex_buffer_desc.ByteWidth = (UINT)(sizeof(obj_data.at(0)) * obj_data.size());

	D3D11_SUBRESOURCE_DATA vertex_subresource = {};
	vertex_subresource.pSysMem = obj_data.data();

	ID3D11Buffer* vertex_buffer = {};
	ok = device->CreateBuffer(&vertex_buffer_desc, &vertex_subresource, &vertex_buffer);

	float fov = XMConvertToRadians(45.0f);
	XMMATRIX proj = XMMatrixPerspectiveFovLH(fov, (float)client_width / (float)client_height, 0.1f, 100.0f);
	D3D11_BUFFER_DESC projection_buffer_desc = {};
	projection_buffer_desc.Usage = D3D11_USAGE_DEFAULT;
	projection_buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	projection_buffer_desc.ByteWidth = sizeof(XMMATRIX);

	D3D11_SUBRESOURCE_DATA projection_subresource = {};
	projection_subresource.pSysMem = &proj;

	ID3D11Buffer* projection_buffer = {};
	ok = device->CreateBuffer(&projection_buffer_desc, &projection_subresource, &projection_buffer);
	AssertOK(ok);

	D3D11_BUFFER_DESC transform_buffer_desc = {};
	transform_buffer_desc.Usage = D3D11_USAGE_DEFAULT;
	transform_buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	transform_buffer_desc.ByteWidth = sizeof(XMMATRIX);

	ID3D11Buffer* transform_buffer = {};
	ok = device->CreateBuffer(&transform_buffer_desc, 0, &transform_buffer);
	AssertOK(ok);

	ID3D11Buffer* constant_buffers[] = {projection_buffer, transform_buffer};

	D3D11_INPUT_ELEMENT_DESC input_layout_desc[] = 
		{
			{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
			{"COLOR", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
		};

	ID3D11InputLayout* input_layout = {};
	ok = device->CreateInputLayout(input_layout_desc, 2, terrain_vs_array, sizeof(terrain_vs_array), &input_layout);
	AssertOK(ok);

	UINT vertex_data_stride = sizeof(Vertex_PosColor);
	UINT vertex_start_offset = 0;

	ShowWindow(window_handle, show_cmd);	

	const FLOAT clear_col[4] = {0.529f, 0.808f, 0.922f, 1.0f};

	MSG message = {};
	float angle = 0.0f;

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

		device_context->ClearRenderTargetView(rt_view, clear_col);
		device_context->ClearDepthStencilView(ds_view, D3D11_CLEAR_DEPTH, 1.0f, 0);

		device_context->IASetVertexBuffers(0, 1, &vertex_buffer, &vertex_data_stride, &vertex_start_offset);
		device_context->IASetInputLayout(input_layout);
		device_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		XMMATRIX rot = XMMatrixRotationY(angle);
		float obj_height = max_y - min_y;
		float screen_fill_percentage = 0.6f;
		float z_translation = (obj_height / 2.0f) / (screen_fill_percentage * tanf(fov / 2.0f));
		float y_translation = 0;
		if (min_y > 0)
		{
			y_translation = -(max_y - min_y) / 2.0f;
		}

		XMMATRIX translate = XMMatrixTranslation(0.0f, y_translation, z_translation);
		XMMATRIX transform = XMMatrixMultiply(rot, translate);
		device_context->UpdateSubresource(transform_buffer, 0, 0, &transform, 0, 0);
		device_context->VSSetShader(vertex_shader, 0, 0);
		device_context->VSSetConstantBuffers(0, 2, constant_buffers);

		device_context->RSSetState(rasterizer_state);
		device_context->RSSetViewports(1, &viewport);

		device_context->PSSetShader(pixel_shader, 0, 0);

		device_context->OMSetRenderTargets(1, &rt_view, ds_view);
		device_context->OMSetDepthStencilState(ds_state, 1);

		device_context->Draw((UINT)obj_data.size(), 0);
		swapchain->Present(1, 0);

		angle += XM_PI / 60;
		if (angle > 2 * XM_PI) 
		{
			angle = 0.0f;
		}
	}

	return 0;
}


