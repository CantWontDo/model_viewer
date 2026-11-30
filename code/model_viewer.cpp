#define WIN32_LEAN_AND_MEAN
#pragma warning(push, 0)
#include <windows.h>
#include <windowsx.h>
#include <d3d11.h>
#include <dxgi.h>
#include "vertex_shader.h"
#include "pixel_shader.h"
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

// disable asserts for release
#define AssertOK(hr) //do { if (FAILED(hr)) { __debugbreak(); } } while (0)

struct Vertex_PosColor
{
	XMFLOAT3 pos;
	XMFLOAT3 col;
};

// tracks mouse dragging so I can convert to rotation
int x_click_start = 0;
int y_click_start = 0;
int x_click_end = 0;
int y_click_end = 0;

float pitch = 0.0f;
// It's tricky to choose an initial rotation because the orientation of the .obj model
// isn't really standardized but this seems reasonable.
float yaw = XM_PI;
bool is_dragging = false;

// win32 requires this callback function for all window messages
LRESULT CALLBACK window_proc(HWND window_handle, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message) 
	{
		case WM_DESTROY:
		{
			running = false;
			return 0;
		}
		case WM_CLOSE:
		{	
			running = false;
			return 0;
		}
		case WM_KEYDOWN:
		{
			// Exit program when clicking escape
			if (wparam == VK_ESCAPE)
			{
				running = false;
			}
			return 0;
		} 
		case WM_LBUTTONDOWN:
		{
			SetCapture(window_handle);
			x_click_start = GET_X_LPARAM(lparam);
			y_click_start = GET_Y_LPARAM(lparam);
			is_dragging = true;

			// whenever I break, I want to retain default behavior in addition to my changes.
			break;
		} 
		case WM_MOUSEMOVE:
		{
			if (is_dragging)
			{			
				x_click_end = GET_X_LPARAM(lparam);
				y_click_end = GET_Y_LPARAM(lparam);

				float x_change = (float)x_click_end - (float)x_click_start;
				float y_change = (float)y_click_end - (float)y_click_start;

				// This needs to be done otherwise there is way too much rotation.
				x_click_start = x_click_end;
				y_click_start = y_click_end;

				RECT client_rect = {};
				GetClientRect(window_handle, &client_rect);

				// Converts from [-width/height, width/height] to [-1.0, 1.0]
				x_change /= (float)client_rect.right;
				y_change /= (float)client_rect.bottom;

				float drag_sensitivity_multiplier = 1.25f;
				pitch -= y_change * XM_PI * drag_sensitivity_multiplier;
				yaw -= x_change * XM_PI * drag_sensitivity_multiplier;
			}
			break;
		} 
		case WM_LBUTTONUP:
		{
			if (is_dragging)
			{
				is_dragging = false;
			}
			ReleaseCapture();
			break;
		} 
		default: 
		{
			return DefWindowProc(window_handle, message, wparam, lparam);
		}
	}	

	return DefWindowProc(window_handle, message, wparam, lparam);
}

// Vertex data to be indexed into for faces
std::vector<XMFLOAT3> pos_vertices;
std::vector<XMFLOAT3> normals;

// Stores actual vertex data that will be loaded into our vertex buffer
std::vector<Vertex_PosColor> obj_data;

// This is quite slow so the start up time is really high, especially for .obj files with higher sizes.
void parse_face_vertex(std::string vertex)
{
	// ignore all texture indices
	size_t slash_pos = vertex.find("/");
	size_t double_slash_pos = vertex.find("//");

	int position = 0;
	int normal = 0;
	// It is in the v//vn format, so there isn't any need to skip the texture coordinate.
	if (double_slash_pos != std::string::npos)
	{
		size_t start = 0;
		size_t end = double_slash_pos;
		position = std::stoi(vertex.substr(start, end - start));

		// skip the double slash
		start = end + 2;
		normal = std::stoi(vertex.substr(start));
	}
	// texture coordinate is in between vertex and normal, so I need to skip it
	else 
	{
		size_t start = 0;
		size_t end = slash_pos;
		position = std::stoi(vertex.substr(start, end - start));

		// skip first single slash
		vertex = vertex.substr(end + 1);

		// skip second single slash
		start = vertex.find("/") + 1;
		normal = std::stoi(vertex.substr(start));
	}

	// basic support for negative indexing 
	// .obj uses 1-based indexing only when positive so I need to convert to 0-based indexing.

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

int WINAPI WinMain(HINSTANCE instance, HINSTANCE prev_instance, LPSTR cmd, int show_cmd)
{	
	// This allows printf to print to console even if this is a windows subsystem app instead of a console subsystem app.
	// Probably a better way to do this? 
	if (AttachConsole(ATTACH_PARENT_PROCESS))
	{
		FILE* f;
		freopen_s(&f, "CONOUT$", "w", stdout);
		freopen_s(&f, "CONOUT$", "w", stderr);
	}
	
	// Convert LPWSTR representation into a array of strings for easy processing.
	int args_num = 0;
	LPWSTR* args = CommandLineToArgvW(GetCommandLineW(), &args_num);
	bool wireframe = false;

	// needs exactly two arguments (the first one is always executable path.)
	if (args_num != 3)
	{
		printf("Wrong amount of arguments.\n");
		printf("Usage: model_viewer *.obj wireframe(true/false)\n");
		return 0;
	}
	else 
	{	
		// the args are wide strings for some reason, so i need to convert.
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
		// Very slow
		while (std::getline(obj, line))
		{
			
			std::istringstream line_data(line);
			// checks if the line is a position vertex or normal.
			// Skip anything else like materials, texture coordinates, nurbs, etc.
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

	float fov = XM_PIDIV4;

	XMVECTOR vertex_min = XMVectorReplicate(FLT_MAX);
	XMVECTOR vertex_max = XMVectorReplicate(-FLT_MAX);
	// find bounding box for model by getting farthest away points
	for (const XMFLOAT3& p : pos_vertices)
	{
	    XMVECTOR v = XMLoadFloat3(&p);
	    vertex_min = XMVectorMin(vertex_min, v);
	    vertex_max = XMVectorMax(vertex_max, v);
	}

	// find center of bounding_box
	XMVECTOR center = XMVectorScale(XMVectorAdd(vertex_min, vertex_max), 0.5f);

	// get size of bounding box from center to one bounding point ("radius")
	float size = XMVectorGetX(XMVector3Length(XMVectorSubtract(vertex_max, vertex_min))) * 0.5f;

	// how much to translate the model so it's fully visible on screen
	float screen_fill_percentage = 0.86f;
	float distance = size / (screen_fill_percentage * tanf(fov / 2.0f));

	// get vector pointing from center of bounding box to origin
	XMMATRIX to_center = XMMatrixTranslationFromVector(XMVectorNegate(center));

	// Set up window properties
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


	// The swapchain is what handles swapping the old frame with the one we just rendered.
	DXGI_SWAP_CHAIN_DESC swapchain_desc = {};

	swapchain_desc.BufferDesc.RefreshRate = {60, 1};
	// I use this format because I want alpha (even if I'm not currently using it, it'll be necessary for custom textures in the future.)
	swapchain_desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapchain_desc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_PROGRESSIVE;
	swapchain_desc.BufferDesc.Scaling = DXGI_MODE_SCALING_CENTERED;

	// https://learn.microsoft.com/en-us/windows/win32/api/dxgicommon/ns-dxgicommon-dxgi_sample_desc
	// I don't want built-in antialiasing since I want to try implementing my own later.
	swapchain_desc.SampleDesc.Count = 1;
	swapchain_desc.SampleDesc.Quality = 0;

	// This sets up a double buffer so you don't present a frame that isn't done rendering yet.
	// I don't think it's needed for something this simple but I've heard that it's good practice.
	swapchain_desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapchain_desc.BufferCount = 2;

	swapchain_desc.OutputWindow = window_handle;
	// Full-screen causes weird scaling issues.
	swapchain_desc.Windowed = true;	

	// This is the recommended one, but apparently it disables automatic MSAA? 
	// I might have misinterpreted the docs.
	swapchain_desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

	// These are pretty old so I'm just assuming these will be supported.
	// This probably won't run on a really old laptop.
	D3D_FEATURE_LEVEL feature_levels[] =
    {
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0
    };
    
    HRESULT ok = {};

    IDXGISwapChain* swapchain = {};
    ID3D11Device* device = {};
    // There are methods to create them separately but this seems simpler.
    ID3D11DeviceContext* device_context = {};
	ok = D3D11CreateDeviceAndSwapChain(0, D3D_DRIVER_TYPE_HARDWARE, 0, 0, feature_levels, 2, D3D11_SDK_VERSION,
		&swapchain_desc, &swapchain, &device, 0, &device_context);
	AssertOK(ok);

	// holds the actual pixels that we render
	ID3D11Texture2D* backbuffer = {};
	ok = swapchain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backbuffer);
	AssertOK(ok);

	// D3D11 forces you to interact with backbuffer through this view instead of directly.
	// I don't have enough experience to understand why but it's probably for good reasons.
	ID3D11RenderTargetView* rt_view = {};
	ok = device->CreateRenderTargetView(backbuffer, 0, &rt_view);
	AssertOK(ok);

	// holds the depth values (how far each pixel is in 3d space)
	// allows triangles that are behind get covered up
	D3D11_TEXTURE2D_DESC ds_buffer_desc = {};
	ds_buffer_desc.Width = (UINT)client_width;
	ds_buffer_desc.Height = (UINT)client_height;
	ds_buffer_desc.Format = DXGI_FORMAT_D32_FLOAT;
	// Every buffer needs to have the same sampling description.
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

	// I don't care about stencils so I just disable it.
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
	// Gets rid of all the solid fills so we can see the triangles easier.
	if (wireframe)
	{
		rasterizer_desc.FillMode = D3D11_FILL_WIREFRAME;
	}
	rasterizer_desc.CullMode = D3D11_CULL_BACK; 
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

	// I used precompiled shaders for easy portability. They are just giant byte arrays inside header files generated
	// by d3d11's fxc compiler.
	ID3D11VertexShader* vertex_shader = {};
	ok = device->CreateVertexShader(vs_array, sizeof(vs_array), 0, &vertex_shader);
	AssertOK(ok);

	ID3D11PixelShader* pixel_shader = {};
	ok = device->CreatePixelShader(ps_array, sizeof(ps_array), 0, &pixel_shader);
	AssertOK(ok);

	// holds all of the .obj data
	D3D11_BUFFER_DESC vertex_buffer_desc = {};
	vertex_buffer_desc.Usage = D3D11_USAGE_DEFAULT;
	vertex_buffer_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	vertex_buffer_desc.ByteWidth = (UINT)(sizeof(obj_data.at(0)) * obj_data.size());

	D3D11_SUBRESOURCE_DATA vertex_subresource = {};
	vertex_subresource.pSysMem = obj_data.data();

	ID3D11Buffer* vertex_buffer = {};
	ok = device->CreateBuffer(&vertex_buffer_desc, &vertex_subresource, &vertex_buffer);

	// The projection matrix makes it so there is perspective in the model and corrects its proportions to match
	// the aspect ratio of the screen.
	XMMATRIX proj = XMMatrixPerspectiveFovLH(fov, (float)client_width / (float)client_height, 0.1f, 100.0f);
	D3D11_BUFFER_DESC projection_buffer_desc = {};
	projection_buffer_desc.Usage = D3D11_USAGE_DEFAULT;
	projection_buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	projection_buffer_desc.ByteWidth = sizeof(XMMATRIX);

	D3D11_SUBRESOURCE_DATA projection_subresource = {};
	projection_subresource.pSysMem = &proj;

	// I have the projection matrix in a separate constant buffer than the transform matrix
	// that can be recalculated each frame because it seems like a waste to reupload the same
	// data to the gpu over and over when the projection matrix is only calculated once.
	// I don't have any concrete proof that this would affect performance, it's just based on intuition.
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

	// This needs to match the layout of the attributes in my vertex shader.
	D3D11_INPUT_ELEMENT_DESC input_layout_desc[] = 
		{
			{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
			{"COLOR", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
		};

	ID3D11InputLayout* input_layout = {};
	ok = device->CreateInputLayout(input_layout_desc, 2, vs_array, sizeof(vs_array), &input_layout);
	AssertOK(ok);

	UINT vertex_data_stride = sizeof(Vertex_PosColor);
	UINT vertex_start_offset = 0;

	ShowWindow(window_handle, show_cmd);		
	SetCapture(window_handle);

	// I need to have a pointer to this for some reason instead of just initializing in place as a function argument for some reason.
	const FLOAT clear_col[4] = {0.529f, 0.808f, 0.922f, 1.0f};

	MSG message = {};

	while (running) 
	{
		// sends all messages to my window procedure
		// most just use the default implementation but there are a few I need to alter.
		while (PeekMessageA(&message, window_handle, 0, 0, PM_REMOVE)) {
			TranslateMessage(&message);
			DispatchMessage(&message);

			// I implemented something wrong so this never actually gets hit but this is how it should be handled.
			if (message.message == WM_QUIT) {
				running = false;
				continue;
			}
		}

		// Clear the screen
		device_context->ClearRenderTargetView(rt_view, clear_col);
		device_context->ClearDepthStencilView(ds_view, D3D11_CLEAR_DEPTH, 1.0f, 0);

		// Load in the vertex buffer and tell d3d11 how to interpret it.
		device_context->IASetVertexBuffers(0, 1, &vertex_buffer, &vertex_data_stride, &vertex_start_offset);
		device_context->IASetInputLayout(input_layout);
		device_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		// clamp pitch to prevent gimbal lock (which looks weird)
		float max_pitch = XM_PIDIV2 - 0.01f;
		if (pitch > max_pitch)
		{
			pitch = max_pitch;
		}
		else if (pitch < -max_pitch)
		{
			pitch = -max_pitch;
		}


		XMMATRIX rot = XMMatrixRotationY(yaw) * XMMatrixRotationX(pitch);
		// does some fancy math to try to keep the obj in full view no matter how big or small it is.
		XMMATRIX transform = to_center * rot * XMMatrixTranslation(0.0f, 0.0f, distance);
		device_context->UpdateSubresource(transform_buffer, 0, 0, &transform, 0, 0);
		device_context->VSSetShader(vertex_shader, 0, 0);
		device_context->VSSetConstantBuffers(0, 2, constant_buffers);

		device_context->RSSetState(rasterizer_state);
		device_context->RSSetViewports(1, &viewport);

		device_context->PSSetShader(pixel_shader, 0, 0);

		device_context->OMSetRenderTargets(1, &rt_view, ds_view);
		device_context->OMSetDepthStencilState(ds_state, 1);

		// draws the whole model in one draw call
		device_context->Draw((UINT)obj_data.size(), 0);
		swapchain->Present(1, 0);
	}

	return 0;
}


