#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <cstdlib>
#include <ctime>
#include <cmath>

using namespace geode::prelude;

// Variável global simples para detectar se o jogador clicou/pulou durante o Operator
static bool g_operatorActive = false;
static bool g_operatorPunish = false;

class $modify(NullscapePlayer, PlayerObject) {
    bool pushButton(PlayerButton btn) {
        if (g_operatorActive) {
            g_operatorPunish = true;
        }
        return PlayerObject::pushButton(btn);
    }
};

class $modify(NullscapePlayLayer, PlayLayer) {
    struct Fields {
        float m_spawnTimer = 0.0f;
        float m_nextSpawn = 4.0f;

        // Mart
        CCLayerColor* m_martBody = nullptr;
        CCLayerColor* m_martHandle = nullptr;
        bool m_martActive = false;
        float m_martTimer = 0.0f;

        // ICBM
        CCLayerColor* m_icbmWarning = nullptr;
        CCLayerColor* m_icbmMissile = nullptr;
        bool m_icbmActive = false;
        float m_icbmTimer = 0.0f;
        float m_icbmTargetX = 0.0f;

        // Operator
        CCLayerColor* m_opTint = nullptr;
        CCLayerColor* m_opEyeOuter = nullptr;
        CCLayerColor* m_opEyePupil = nullptr;
        bool m_opRunning = false;
        float m_opTimer = 0.0f;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        std::srand(static_cast<unsigned>(std::time(nullptr)));
        g_operatorActive = false;
        g_operatorPunish = false;
        m_fields->m_nextSpawn = 3.5f;
        return true;
    }

    void onQuit() {
        g_operatorActive = false;
        g_operatorPunish = false;
        PlayLayer::onQuit();
    }

    void spawnMart() {
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        m_fields->m_martActive = true;
        m_fields->m_martTimer = 0.0f;

        m_fields->m_martBody = CCLayerColor::create({30, 100, 255, 255}, 55.0f, 35.0f);
        m_fields->m_martBody->setPosition({winSize.width / 2, winSize.height - 60.0f});
        this->addChild(m_fields->m_martBody, 100);

        m_fields->m_martHandle = CCLayerColor::create({120, 80, 40, 255}, 12.0f, 45.0f);
        m_fields->m_martHandle->setPosition({21.5f, 35.0f});
        m_fields->m_martBody->addChild(m_fields->m_martHandle);

        FMODAudioEngine::sharedEngine()->playEffect("explode_11.ogg");
    }

    void spawnICBM() {
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        m_fields->m_icbmActive = true;
        m_fields->m_icbmTimer = 0.0f;

        auto playerPos = m_player1->convertToWorldSpace({0, 0});
        m_fields->m_icbmTargetX = playerPos.x;

        m_fields->m_icbmWarning = CCLayerColor::create({255, 0, 0, 110}, 90.0f, winSize.height);
        m_fields->m_icbmWarning->setPosition({m_fields->m_icbmTargetX - 45.0f, 0.0f});
        this->addChild(m_fields->m_icbmWarning, 99);

        m_fields->m_icbmMissile = CCLayerColor::create({70, 70, 75, 255}, 36.0f, 95.0f);
        m_fields->m_icbmMissile->setPosition({m_fields->m_icbmTargetX - 18.0f, winSize.height + 100.0f});
        this->addChild(m_fields->m_icbmMissile, 101);
    }

    void spawnOperator() {
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        m_fields->m_opRunning = true;
        m_fields->m_opTimer = 0.0f;
        g_operatorActive = false;
        g_operatorPunish = false;

        // Filtro escuro de vigilância na tela
        m_fields->m_opTint = CCLayerColor::create({180, 0, 0, 45}, winSize.width, winSize.height);
        this->addChild(m_fields->m_opTint, 98);

        // Visor/Olho do Operator no topo da tela
        m_fields->m_opEyeOuter = CCLayerColor::create({20, 20, 25, 255}, 90.0f, 45.0f);
        m_fields->m_opEyeOuter->setPosition({winSize.width / 2 - 45.0f, winSize.height - 70.0f});
        this->addChild(m_fields->m_opEyeOuter, 102);

        // Pupila (começa amarela = aviso, depois fica vermelha = NÃO CLIQUE!)
        m_fields->m_opEyePupil = CCLayerColor::create({255, 210, 0, 255}, 24.0f, 24.0f);
        m_fields->m_opEyePupil->setPosition({33.0f, 10.5f});
        m_fields->m_opEyeOuter->addChild(m_fields->m_opEyePupil);

        FMODAudioEngine::sharedEngine()->playEffect("playSound_01.ogg");
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (!m_player1 || m_player1->m_isDead) {
            g_operatorActive = false;
            return;
        }

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto playerScreenPos = m_player1->convertToWorldSpace({0, 0});

        // Sorteio das 3 entidades: Mart, ICBM ou Operator
        if (!m_fields->m_martActive && !m_fields->m_icbmActive && !m_fields->m_opRunning) {
            m_fields->m_spawnTimer += dt;
            if (m_fields->m_spawnTimer >= m_fields->m_nextSpawn) {
                m_fields->m_spawnTimer = 0.0f;
                m_fields->m_nextSpawn = 4.0f + (std::rand() % 4);
                int pick = std::rand() % 3;
                if (pick == 0) spawnMart();
                else if (pick == 1) spawnICBM();
                else spawnOperator();
            }
        }

        // 1. Lógica do Mart
        if (m_fields->m_martActive && m_fields->m_martBody) {
            m_fields->m_martTimer += dt;
            auto pos = m_fields->m_martBody->getPosition();

            if (m_fields->m_martTimer < 2.2f) {
                float targetX = playerScreenPos.x - 27.5f;
                pos.x += (targetX - pos.x) * 4.0f * dt;
                pos.y = winSize.height - 65.0f;
                m_fields->m_martBody->setPosition(pos);
            } else if (m_fields->m_martTimer < 2.7f) {
                pos.y -= 950.0f * dt;
                m_fields->m_martBody->setPosition(pos);

                CCRect martBox = {pos.x, pos.y, 55.0f, 35.0f};
                CCRect playerBox = {playerScreenPos.x - 15.0f, playerScreenPos.y - 15.0f, 30.0f, 30.0f};
                if (martBox.intersectsRect(playerBox)) {
                    this->destroyPlayer(m_player1, nullptr);
                }
            } else {
                m_fields->m_martBody->removeFromParent();
                m_fields->m_martBody = nullptr;
                m_fields->m_martActive = false;
            }
        }

        // 2. Lógica do ICBM
        if (m_fields->m_icbmActive && m_fields->m_icbmMissile && m_fields->m_icbmWarning) {
            m_fields->m_icbmTimer += dt;

            if (m_fields->m_icbmTimer < 1.5f) {
                GLubyte alpha = (static_cast<int>(m_fields->m_icbmTimer * 10) % 2 == 0) ? 130 : 50;
                m_fields->m_icbmWarning->setOpacity(alpha);
            } else if (m_fields->m_icbmTimer < 2.0f) {
                auto mPos = m_fields->m_icbmMissile->getPosition();
                mPos.y -= 1400.0f * dt;
                m_fields->m_icbmMissile->setPosition(mPos);

                if (mPos.y <= playerScreenPos.y + 30.0f) {
                    float distX = std::abs(playerScreenPos.x - m_fields->m_icbmTargetX);
                    if (distX < 55.0f) {
                        this->destroyPlayer(m_player1, nullptr);
                    }
                }
            } else {
                m_fields->m_icbmWarning->removeFromParent();
                m_fields->m_icbmMissile->removeFromParent();
                m_fields->m_icbmWarning = nullptr;
                m_fields->m_icbmMissile = nullptr;
                m_fields->m_icbmActive = false;
            }
        }

        // 3. Lógica do Operator (Aviso amarelo -> Olho vermelho: não toque na tela!)
        if (m_fields->m_opRunning && m_fields->m_opEyeOuter && m_fields->m_opEyePupil) {
            m_fields->m_opTimer += dt;

            // Faz a pupila acompanhar a posição do jogador
            float ratio = std::max(0.0f, std::min(1.0f, playerScreenPos.x / winSize.width));
            m_fields->m_opEyePupil->setPosition({8.0f + ratio * 50.0f, 10.5f});

            if (m_fields->m_opTimer < 1.0f) {
                // Fase 1 (1s): Aviso amarelo para você soltar o dedo
                g_operatorActive = false;
            } else if (m_fields->m_opTimer < 2.2f) {
                // Fase 2 (1.2s): Olho vermelho — qualquer clique/pulo mata o jogador
                g_operatorActive = true;
                m_fields->m_opEyePupil->setColor({255, 20, 20});
                if (m_fields->m_opTint) m_fields->m_opTint->setOpacity(95);

                if (g_operatorPunish) {
                    g_operatorActive = false;
                    g_operatorPunish = false;
                    this->destroyPlayer(m_player1, nullptr);
                }
            } else {
                // Encerra o Operator com segurança
                g_operatorActive = false;
                g_operatorPunish = false;
                if (m_fields->m_opTint) m_fields->m_opTint->removeFromParent();
                m_fields->m_opEyeOuter->removeFromParent();
                m_fields->m_opTint = nullptr;
                m_fields->m_opEyeOuter = nullptr;
                m_fields->m_opEyePupil = nullptr;
                m_fields->m_opRunning = false;
            }
        }
    }
};
