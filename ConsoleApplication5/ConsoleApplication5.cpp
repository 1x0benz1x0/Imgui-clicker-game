// Clicker Game - A simple incremental/clicker game using ImGui and DirectX 11
#include <windows.h>
#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>
#include <d3d11.h>
#include <chrono>
#include <thread>
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// DirectX 11 global device objects
static ID3D11Device* g_pd3dDevice = nullptr;                // The D3D11 device used to create GPU resources
static ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;   // The device context for issuing rendering commands
static IDXGISwapChain* g_pSwapChain = nullptr;              // The swap chain that presents frames to the window
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr; // The back buffer render target

// Forward declarations for D3D helper functions and the window procedure
static bool CreateDeviceD3D(HWND hWnd);
static void CleanupDeviceD3D();
static void CreateRenderTarget();
static void CleanupRenderTarget();
static LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

int main(int argc, char* argv[])
{
    // Register a window class for our game window
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"ImGui DX11", nullptr };
    ::RegisterClassExW(&wc);

    // Create the game window (1280x800)
    HWND hwnd = ::CreateWindowExW(0, wc.lpszClassName, L"Clicker Game!", WS_OVERLAPPEDWINDOW, 100, 100, 1280, 800, nullptr, nullptr, wc.hInstance, nullptr);

    // Initialize DirectX 11 device and swap chain; exit if it fails
    if (!CreateDeviceD3D(hwnd))
    {
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    // Initialize ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;   // Enable keyboard controls
    ImGui::StyleColorsDark();                                // Use dark theme

    // Connect ImGui to our Win32 window and D3D11 device
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);
    
    // --- Game state variables ---
    unsigned long long int numberCounter = 0;   // The player's score / currency
    unsigned long long int autoClicker = 0;     // Number of auto clickers purchased
    int multiplier = 1;                          // How many points each manual click gives
    float timer = 0.0f;                          // Accumulator for auto clicker timing
    auto lastTime = std::chrono::high_resolution_clock::now(); // Timestamp of the previous frame

    // --- Main game loop ---
    bool done = false;
    while (!done)
    {
        // Process all pending Windows messages
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

        // Calculate delta time (time elapsed since the last frame)
        auto currentTime = std::chrono::high_resolution_clock::now();
        float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
        lastTime = currentTime;

        // Begin a new ImGui frame
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
       
        // --- UI Layout ---
        ImGui::Begin("Clicker Game");

        // Display the player's current score
        ImGui::Text("%llu", numberCounter);

        // "Click me" button - adds points based on the current multiplier
        if (ImGui::Button("Click me", ImVec2(100.0f, 20.0f)))
        {
            numberCounter += multiplier;
        }
        
        // Upgrade: +1 click power (costs 50 points)
        if (ImGui::Button("1+ click", ImVec2(100.0f, 20.0f)))
        {
            if (numberCounter >= 50)
            {
                numberCounter -= 50;
                multiplier += 1;
            }
        }

        // Upgrade: +5 click power (costs 200 points)
        if (ImGui::Button("5+ click", ImVec2(100.0f, 20.0f)))
        {
            if (numberCounter >= 200)
            {
                numberCounter -= 200;
                multiplier += 5;
            }
        }
        
        // Upgrade: +10 click power (costs 400 points)
        if (ImGui::Button("10+ click", ImVec2(100.0f, 20.0f)))
        {
            if (numberCounter >= 400)
            {
                numberCounter -= 400;
                multiplier += 10;
            }
        }

        // Buy an auto clicker (costs 1 point, also boosts multiplier by 1)
        if (ImGui::Button("Auto Clicker", ImVec2(100.0f, 20.0f)))
        {
            if (numberCounter >= 1)
            {
                numberCounter -= 1;
                autoClicker += 1;
                multiplier++;
            }
        }

        // Auto clicker: every 1 second, add points equal to the number of auto clickers owned
        if (autoClicker >= 1)
        {
            timer += deltaTime;
            if (timer >= 1.0f)
            {
                numberCounter += autoClicker;
                timer -= 1.0f;
            }
        }

        // Close button - quits the application
        if (ImGui::Button("Close"))
            PostQuitMessage(0);

        ImGui::End();

        // --- Rendering ---
        ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);  // Background color (gray-blue)
        ImGui::Render();
        const float clear_color_with_alpha[4] = { clear_color.x * clear_color.w, clear_color.y * clear_color.w, clear_color.z * clear_color.w, clear_color.w };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);  // Set the render target
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color_with_alpha); // Clear to background color
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());  // Draw all ImGui elements

        g_pSwapChain->Present(1, 0);  // Present the frame to the screen (vsync enabled)
    }

    // --- Cleanup ---
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}

// Create the D3D11 device and swap chain for rendering
static bool CreateDeviceD3D(HWND hWnd)
{
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 2;                                      // Double buffer
    sd.BufferDesc.Width = 0;                                 // Use window size
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;      // 32-bit RGBA
    sd.BufferDesc.RefreshRate.Numerator = 60;                // 60 Hz refresh rate
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;      // Allow fullscreen toggle
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;        // Use as render target
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;                                 // No MSAA
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;                                      // Start in windowed mode
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;                // Discard back buffer after present

    UINT createDeviceFlags = 0;
#ifdef _DEBUG
    createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;          // Enable debug layer in debug builds
#endif
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };

    // Try hardware device first, fall back to WARP (software renderer) if unavailable
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags,
        featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED)
        res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags,
            featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

// Release all D3D11 device resources
static void CleanupDeviceD3D()
{
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

// Create the back buffer render target view
static void CreateRenderTarget()
{
    ID3D11Texture2D* pBackBuffer = nullptr;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    if (pBackBuffer)
    {
        g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
        pBackBuffer->Release();
    }
}

// Release the render target view
static void CleanupRenderTarget()
{
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}

// Window procedure - handles OS-level events
static LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    // Let ImGui handle events first (mouse, keyboard, etc.)
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg)
    {
    case WM_SIZE:
        // Resize the swap chain buffers when the window is resized
        if (g_pd3dDevice != nullptr && wParam != SIZE_MINIMIZED)
        {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, LOWORD(lParam), HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
            CreateRenderTarget();
        }
        return 0;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}
