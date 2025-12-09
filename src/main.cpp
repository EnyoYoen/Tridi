#include "raylib.h"

#include "engine/Camera.hpp"
#include "engine/Device.hpp"
#include "engine/Scene.hpp"
#include "engine/ModelLoader.hpp"

#include <chrono>
using namespace std::chrono;

using namespace tridi;

int main(int argc, char* argv[]) {
    const int width = 1920;
    const int height = 1080;

    InitWindow(width, height, "Tridi");
    SetTargetFPS(60);
    
    SetMousePosition(width / 2, height / 2);

    Scene scene;
    tridi::Camera camera(vec3(0.0f, 0.0f, 10.0f), vec3(0.0f, 0.0f, -1.0f));
    scene.setCamera(camera);
    PointLight pointLight(vec3(0.0f, -5.0f, 5.0f), vec3(255.0f, 255.0f, 255.0f), 1.5f);
    scene.addLight(pointLight);

    std::cout << "Loading model..." << std::endl;
    //tridi::Mesh mesh = ModelLoader::loadModel("../assets/Penguin.obj", "../assets/Textures/Penguin.bytes");
    //tridi::Mesh mesh = ModelLoader::loadModel("../assets/Suzanne.obj");
    //tridi::Mesh mesh = ModelLoader::loadModel("../assets/Cube.obj");
    //tridi::Mesh mesh = ModelLoader::loadModel("../assets/Dragon.obj");
    tridi::Mesh mesh = ModelLoader::loadModel("../assets/Dragon_80K.obj");
    //tridi::Mesh mesh = ModelLoader::loadModel("../assets/Tiger_I.obj");
    if (mesh.valid()) {
        std::cout << "Model loaded successfully." << std::endl;
        mesh.setRotation(vec3(radians(180.0f), radians(180.0f), 0.0f));
        scene.addMesh(mesh);
    } else {
        std::cerr << "Failed to load model." << std::endl;
    }

    Device device(width, height, scene);
    device.initialize();

    Image image;
    image.width = device.getWidth();
    image.height = device.getHeight();
    image.data = (void *)device.getPixelBuffer();
    image.mipmaps = 1,
    image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;

    Texture2D texture = LoadTextureFromImage(image);

    Vector2 mouseOrigin = GetMousePosition();
    float scrollBase = GetMouseWheelMove();

    auto last = high_resolution_clock::now();
    bool showFPS = false;

    while (!WindowShouldClose()) {
        Vector2 mousePosition = GetMousePosition();
        Vector2 mouseDelta = { mousePosition.x - mouseOrigin.x, mousePosition.y - mouseOrigin.y };
        float scrollDelta = GetMouseWheelMove() - scrollBase;
        scrollBase = GetMouseWheelMove();

        Scene &scene = device.getScene();

        static Vector2 mousePressOrigin = {0, 0};
        static bool dragging = false;

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            mousePressOrigin = mousePosition;
            dragging = true;
        }
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
            dragging = false;
        }
        static vec3 cameraDirection = scene.getCamera().getDirection();
        if (dragging) {
            Vector2 dragDelta = { mousePosition.x - mousePressOrigin.x, mousePosition.y - mousePressOrigin.y };
            // Update direction incrementally based on mouse movement
            cameraDirection.x += dragDelta.x * 0.0005f;
            cameraDirection.y += dragDelta.y * 0.0005f;
            scene.getCamera().setDirection(cameraDirection);
            device.resetAccumulation();
            mousePressOrigin = mousePosition; // Update origin for incremental movement
        }

        // Get current camera direction and right vector
        vec3 forward = normalize(scene.getCamera().getDirection());
        vec3 up = vec3(0.0f, 1.0f, 0.0f);
        vec3 right = normalize(cross(forward, up));
        vec3 position = scene.getCamera().getPosition();
        float moveSpeed = 0.1f;

        if (IsKeyDown(KEY_A)) {
            position -= right * moveSpeed;
            device.resetAccumulation();
        }
        if (IsKeyDown(KEY_D)) {
            position += right * moveSpeed;
            device.resetAccumulation();
        }
        if (IsKeyDown(KEY_W)) {
            position += forward * moveSpeed;
            device.resetAccumulation();
        }
        if (IsKeyDown(KEY_S)) {
            position -= forward * moveSpeed;
            device.resetAccumulation();
        }
        scene.getCamera().setPosition(position);

        if (IsKeyDown(KEY_G)) {
            if (std::chrono::duration_cast<std::chrono::milliseconds>(high_resolution_clock::now() - last).count() > 200) {
                device.BVHDepth--;
                last = high_resolution_clock::now();
            }
        }
        if (IsKeyDown(KEY_H)) {
            if (std::chrono::duration_cast<std::chrono::milliseconds>(high_resolution_clock::now() - last).count() > 200) {
                device.BVHDepth++;
                last = high_resolution_clock::now();
            }
        }
        if (IsKeyPressed(KEY_Z)) {
            if (std::chrono::duration_cast<std::chrono::milliseconds>(high_resolution_clock::now() - last).count() > 200) {
                device.wireframe = !device.wireframe;
                last = high_resolution_clock::now();
            }
        }
        if (IsKeyPressed(KEY_B)) {
            if (std::chrono::duration_cast<std::chrono::milliseconds>(high_resolution_clock::now() - last).count() > 200) {
                device.drawBVH = !device.drawBVH;
                last = high_resolution_clock::now();
            }
        }
        if (IsKeyPressed(KEY_F)) {
            showFPS = !showFPS;
        }
        if (IsKeyPressed(KEY_V)) {
            if (std::chrono::duration_cast<std::chrono::milliseconds>(high_resolution_clock::now() - last).count() > 200) {
                device.shading = (device.shading + 1) % 4;
                last = high_resolution_clock::now();
            }
        }
        if (IsKeyPressed(KEY_R)) {
            if (std::chrono::duration_cast<std::chrono::milliseconds>(high_resolution_clock::now() - last).count() > 200) {
                device.rotate = !device.rotate;
                last = high_resolution_clock::now();
            }
        }

        device.update();
        
        UpdateTexture(texture, device.getPixelBuffer());

        BeginDrawing();
        
        ClearBackground(Color{0, 0, 0, 255});

        DrawTexture(texture, 0, 0, WHITE);

        if (showFPS)
            DrawFPS(10, 10);

        EndDrawing();
    }

    UnloadTexture(texture);
    device.shutdown();
    CloseWindow();

    return 0;
}