#include "raylib.h"

#include "engine/Camera.hpp"
#include "engine/Device.hpp"
#include "engine/Scene.hpp"
#include "engine/ModelLoader.hpp"

#include <chrono>
using namespace std::chrono;

using namespace tridi;

int main(int argc, char* argv[]) {
    const int width = 1280;
    const int height = 720;

    InitWindow(width, height, "Tridi");
    SetTargetFPS(60);
    
    SetMousePosition(width / 2, height / 2);

    Scene scene;
    tridi::Camera camera(vec3(0.0f, 0.0f, 5.0f), vec3(0.0f, 0.0f, -1.0f));
    scene.setCamera(camera);
    PointLight pointLight(vec3(0.0f, -5.0f, 5.0f), vec3(255.0f, 255.0f, 255.0f), 1.5f);
    scene.addLight(pointLight);

    std::cout << "Loading model..." << std::endl;
    tridi::Mesh mesh = ModelLoader::loadModel("../assets/Penguin.obj", "../assets/Textures/Penguin.bytes");
    //tridi::Mesh mesh = ModelLoader::loadModel("../assets/Suzanne.obj");
    //tridi::Mesh mesh = ModelLoader::loadModel("../assets/Dragon.obj");
    //tridi::Mesh mesh = ModelLoader::loadModel("../assets/Tiger_I.obj");
    if (mesh.valid()) {
        std::cout << "Model loaded successfully." << std::endl;
        //mesh.setRotation(vec3(radians(180.0f), radians(180.0f), 0.0f));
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

    while (!WindowShouldClose()) {
        Vector2 mousePosition = GetMousePosition();
        Vector2 mouseDelta = { mousePosition.x - mouseOrigin.x, mousePosition.y - mouseOrigin.y };
        float scrollDelta = GetMouseWheelMove() - scrollBase;
        scrollBase = GetMouseWheelMove();

        Scene &scene = device.getScene();

        scene.getCamera().setDirection(vec3(mouseDelta.x * 0.0035f, mouseDelta.y * 0.0035f, -1.0f));

        if (IsKeyDown(KEY_A)) {
            scene.getCamera().setPosition(scene.getCamera().getPosition() + vec3(-0.1f, 0.0f, 0.0f));
        }
        if (IsKeyDown(KEY_D)) {
            scene.getCamera().setPosition(scene.getCamera().getPosition() + vec3(0.1f, 0.0f, 0.0f));
        }
        if (IsKeyDown(KEY_W)) {
            scene.getCamera().setPosition(scene.getCamera().getPosition() + vec3(0.0f, 0.0f, -0.1f));
        }
        if (IsKeyDown(KEY_S)) {
            scene.getCamera().setPosition(scene.getCamera().getPosition() + vec3(0.0f, 0.0f, 0.1f));
        }

        if (IsKeyDown(KEY_G)) {
            if (std::chrono::duration_cast<std::chrono::milliseconds>(high_resolution_clock::now() - last).count() > 1000) {
                device.BVHDepth--;
                last = high_resolution_clock::now();
            }
        }
        if (IsKeyDown(KEY_H)) {
            if (std::chrono::duration_cast<std::chrono::milliseconds>(high_resolution_clock::now() - last).count() > 1000) {
                device.BVHDepth++;
                last = high_resolution_clock::now();
            }
        }

        device.update();
        
        UpdateTexture(texture, device.getPixelBuffer());

        BeginDrawing();
        
        ClearBackground(Color{0, 0, 0, 255});

        DrawTexture(texture, 0, 0, WHITE);

        DrawFPS(10, 10);

        EndDrawing();
    }

    UnloadTexture(texture);
    device.shutdown();
    CloseWindow();

    return 0;
}