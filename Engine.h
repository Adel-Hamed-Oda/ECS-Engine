#pragma once

#include "Config.h"

#include "core/window/Window.h"
#include "core/scenes/Scene.h"
#include "core/global/EngineTime.h"

// F you


#include "core/events/Action.h"
#include "core/events/Event.h"

#include "core/inbuilt/components/Transform.h"
#include "core/inbuilt/components/Transform2D.h"
#include "core/inbuilt/components/Camera.h"
#include "core/inbuilt/components/Camera2D.h"
#include "core/inbuilt/components/Fog.h"
#include "core/inbuilt/components/PointLight.h"
#include "core/inbuilt/components/DirectionalLight.h"
#include "core/inbuilt/components/SpotLight.h"
#include "core/inbuilt/components/MeshRenderer.h"
#include "core/inbuilt/components/TextRenderer.h"
#include "core/inbuilt/components/ImageRenderer.h"
#include "core/inbuilt/components/Button.h"
#include "core/inbuilt/components/Collider3D.h"
#include "core/inbuilt/components/BoxCollider3D.h"
#include "core/inbuilt/components/SphereCollider3D.h"
#include "core/inbuilt/components/RigidBody.h"
#include "core/inbuilt/components/AnimationData.h"
#include "core/inbuilt/components/Animator.h"
#include "core/inbuilt/components/AudioSource.h"
#include "core/inbuilt/systems/ButtonSystem.h"
#include "core/inbuilt/systems/AnimatorSystem.h"
#include "core/inbuilt/systems/PhysicsSystem.h"
#include "core/inbuilt/systems/Collider3DHandler.h"
#include "core/inbuilt/systems/LightCollectionSystem.h"
#include "core/inbuilt/systems/ShadowMapSystem.h"
#include "core/inbuilt/systems/SkyboxRenderSystem.h"
#include "core/inbuilt/systems/WorldSpaceRenderSystem.h"
#include "core/inbuilt/systems/ScreenSpaceRenderSystem.h"
#include "core/inbuilt/scenes/DebugScene.h"

#include "core/rendering/material/Material.h"
#include "core/rendering/material/WorldspaceMaterial.h"
#include "core/rendering/material/DefaultMaterial.h"
#include "core/rendering/material/UnlitMaterial.h"
#include "core/rendering/material/ScreenspaceMaterial.h"
#include "core/rendering/material/TextMaterial.h"
#include "core/rendering/material/ImageMaterial.h"

#include "core/rendering/mesh/Mesh.h"
#include "core/rendering/mesh/Primitives.h"
#include "core/rendering/texture/TextureEnums.h"
#include "core/rendering/texture/Texture.h"
#include "core/rendering/font/Font.h"
#include "core/rendering/shader/Shader.h"
#include "core/rendering/Renderer.h"
#include "core/asset_management/ModelLoader/ModelLoader.h"

#include "anim/Timer.h"
#include "anim/Tween.h"

#include "peripherals/KeyBoard.h"
#include "peripherals/KeyCode.h"
#include "peripherals/Mouse.h"

class Engine {
public:
    static void init();
    static void run();
    static void terminate();

private:
    inline static bool active = false;
    inline static float deltaTime = 0.0f;

    static void MainLoop();
    static void UpdateScenes();
    static void RenderWindows();
};
