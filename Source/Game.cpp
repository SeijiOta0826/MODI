#include "Game.h"
#include "ScreenConfig.h"
#include "InputManager.h"
#include "Master.h"
#include "EffekseerManager.h"
#include "SaveDataManager.h"


#include <algorithm>
#include <chrono>

using namespace std::chrono_literals;

Game::Game()
{
    if (!InitializeDxLib()) {
        return;
    }

    // 各マネージャーのポインタ受け渡し（EffectManagerはScene側で持つため除外）
    Master::mpResource = &m_resourceManager;
    Master::mpFontManager = &m_fontManager;
    Master::mpSceneManager = &m_sceneManager;

    InputManager::GetInstance().InitializeButton();
    InputManager::GetInstance().InitializeAxis();
    m_cursor.Initialize();

    // セーブデータの読み込み(最初のシーンを作る前に、ItemRecord / GameProgress へ反映しておく)
    SaveDataManager::GetInstance().Load();

    m_sceneManager.Initialize();

    m_initSuccess = true;
    m_isRunning = true;
    m_lastFrameTime = std::chrono::steady_clock::now();

    {
        // -- フォントのロード -- //
        Master::mpFontManager->LoadFontFile("Resource/Font/PixelMplus10-Regular.ttf");

        // -- デフォルトフォント -- //
        FontDesc defaultDesc;                     // 全部デフォルト値 = DxLib標準フォント
        Master::mpFontManager->Register(FontId::Default, defaultDesc);

        // -- タイトル,見出し -- //
        FontDesc titleDesc;
        titleDesc.name = "PixelMplus10";                // .ttf内部のフォント名
        titleDesc.size = 96;
        titleDesc.fontType = DX_FONTTYPE_EDGE;
        titleDesc.edgeSize = 0;
        Master::mpFontManager->Register(FontId::Title, titleDesc);

        // -- タイトル,見出し -- //
        FontDesc subTitleDesc;
        subTitleDesc.name = "PixelMplus10";                // .ttf内部のフォント名
        subTitleDesc.size = 32;
        subTitleDesc.fontType = DX_FONTTYPE_EDGE;
        subTitleDesc.edgeSize = 0;
        Master::mpFontManager->Register(FontId::SubTitle, subTitleDesc);

        // -- ボタン -- //
        FontDesc buttonDesc;
        subTitleDesc.name = "PixelMplus10";                // .ttf内部のフォント名
        subTitleDesc.size = 70;
        subTitleDesc.fontType = DX_FONTTYPE_EDGE;
        subTitleDesc.edgeSize = 0;
        Master::mpFontManager->Register(FontId::Button, subTitleDesc);

        // -- ゲーム中HUD -- //
        FontDesc hudDesc;
        hudDesc.name = "PixelMplus10";
        hudDesc.size = 44;	// 56 → 44
        hudDesc.fontType = DX_FONTTYPE_EDGE;
        hudDesc.edgeSize = 0;
        Master::mpFontManager->Register(FontId::HUD, hudDesc);

        // -- メッセージウィンドウ(MessageUI) -- //
        FontDesc messageDesc;
        messageDesc.name = "PixelMplus10";
        messageDesc.size = 36;
        messageDesc.fontType = DX_FONTTYPE_EDGE;
        Master::mpFontManager->Register(FontId::Message, messageDesc);
    }
}

Game::~Game()
{
    if (m_initSuccess) {
        // 終了時の保険の保存(クリア時にも保存しているので、通常は内容が変わらない)
        SaveDataManager::GetInstance().Save();

        m_cursor.Finalize();
        m_sceneManager.Finalize();
        m_fontManager.Clear();

        Master::mpSceneManager = nullptr;
        Master::mpFontManager = nullptr;
        Master::mpResource = nullptr;
    }

    EffekseerManager::GetInstance().Finalize();
    DxLib_End();
}

bool Game::InitializeDxLib()
{
    ChangeWindowMode(TRUE);
    SetMainWindowText("MOD!");

    SetGraphMode(
        static_cast<int>(ScreenConfig::SCREEN_WIDTH),
        static_cast<int>(ScreenConfig::SCREEN_HEIGHT),
        32
    );

    SetWaitVSyncFlag(TRUE);

    SetUseDirect3DVersion(DX_DIRECT3D_11); 

    if (DxLib_Init() == -1) {
        return false;
    }
    
    if (!EffekseerManager::GetInstance().Initialize())
    {
        DxLib_End();
        return false;
    }

    SetDrawScreen(DX_SCREEN_BACK);

    SetUseZBufferFlag(TRUE);
    SetWriteZBufferFlag(TRUE);
    SetUseLighting(TRUE);

    SetLightDifColor(GetColorF(1.0f, 0.8f, 0.4f, 0.0f));
    SetLightAmbColor(GetColorF(3.2f, 3.2f, 3.2f, 0.0f));

    return true;
}

void Game::Run()
{
    if (!m_initSuccess) {
        return;
    }

    while (m_isRunning 
        && !m_sceneManager.IsQuitRequested()
        && ProcessMessage() == 0) {

        /*if (CheckHitKey(KEY_INPUT_ESCAPE) != 0) {
            m_isRunning = false;
            break;
        }*/
        
        const auto currentTime = std::chrono::steady_clock::now();
        std::chrono::duration<double> frameTime = currentTime - m_lastFrameTime;
        m_lastFrameTime = currentTime;

        frameTime = std::clamp(frameTime, 0.0s, 0.2s);
        m_accumulator += frameTime;

        int stepCount{ 0 };
        const std::chrono::duration<double> fixedStep = FIXED_TIMESTEP;

        while (m_accumulator >= fixedStep && stepCount < MAX_SIMULATION_STEPS) {
            InputManager::GetInstance().Update();
            UpdateLogic(fixedStep.count());
            m_accumulator -= fixedStep;
            ++stepCount;
        }

        Draw();
        ScreenFlip();
    }
}

void Game::UpdateLogic(double deltaTime)
{
    // シーンの更新（この中でシーンが所有するEffectManagerが更新される）
    m_sceneManager.Update(static_cast<float>(deltaTime));
}

void Game::Draw()
{
    ClearDrawScreen();

    // 1. 3Dシーン描画
    SetUseZBufferFlag(TRUE);
    SetWriteZBufferFlag(TRUE);
    SetUseLighting(TRUE);

    m_sceneManager.Draw();

    // 2. 2D描画（ZバッファOFF）
    SetUseZBufferFlag(FALSE);
    SetWriteZBufferFlag(FALSE);
    SetUseLighting(FALSE);


    // 3. 最前面カーソル
    m_cursor.Draw();

    // 4. ステート復元
    SetUseZBufferFlag(TRUE);
    SetWriteZBufferFlag(TRUE);
    SetUseLighting(TRUE);
}