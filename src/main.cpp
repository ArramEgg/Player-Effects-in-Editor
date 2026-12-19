#include <Geode/Geode.hpp>
#include <Geode/binding/GJBaseGameLayer.hpp>
#include <Geode/binding/PlayerObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <eclipse.eclipse-menu/eclipse.hpp>

using namespace eclipse;
using namespace geode::prelude;


class $modify(PEIEGJBaseGameLayer, GJBaseGameLayer) {
	struct Fields
	{
		std::vector<Ref<EffectGameObject>> triggers;
	};
	
	bool init() {
		if (!GJBaseGameLayer::init()) return false;
		m_fields.self();
		return true;
	}
	
    void createPlayer() {
        GJBaseGameLayer::createPlayer();
        if (m_player1) {
            if (m_isEditor) {
                m_player1->addAllParticles();
            }
        }
    }
	
    void toggleDualMode(GameObject* object, bool dual, PlayerObject* player, bool noEffects) {
        GJBaseGameLayer::toggleDualMode(object, dual, player, noEffects);
        if (m_isEditor) {
            if (m_gameState.m_isDualMode) {
                m_player2->addAllParticles();
            }
        }
    }
	
	
	/*---------------------------------
	The Part Where I Reinvent the Wheel
	---------------------------------*/
	// EffectGameObject::triggerObject() wasn't called for object 32 or 33 unless "Touch Triggered" was enabled so that's my reasoning for this trash
	// It's relatively simple because I can't think of any levels using 2.2 mechanics on top of GhostTrail triggers off the top of my head
	// Will expand upon in the future if that becomes an issue, but I think It'll be fine for now =P
	
	
	void resetLevelVariables() {
		GJBaseGameLayer::resetLevelVariables();
		if (!this->m_objects) return;
		if (!m_fields->triggers.empty()) {
			m_fields->triggers.clear();
		}
	}
	
	void setupLevelStart(LevelSettingsObject* settings) {
		GJBaseGameLayer::setupLevelStart(settings);
		if (this->m_isEditor) {
			populateArray();
		}
	}
	
	void update(float dt) {
		GJBaseGameLayer::update(dt);
		if (this->m_isEditor && this->m_playbackMode != PlaybackMode::Paused) {
			checkTriggers();
		}
	}
	
	void populateArray() {
		for (int i = 0; i < this->m_objects->count(); i++) {
			auto object = static_cast<EffectGameObject*>(this->m_objects->objectAtIndex(i));
			if (object->m_objectID == 32 || object->m_objectID == 33) {
				if (!object->m_isTouchTriggered) {
					m_fields->triggers.push_back(object);
				}
			}
		}
	}
	
	void checkTriggers() {
		if (this->m_player1) {
			for (auto i = m_fields->triggers.begin(); i != m_fields->triggers.end();) {
				auto& obj = *i;
				float triX = obj->getRealPosition().x;
				bool p1Passed = triX < this->m_player1->getRealPosition().x;
				bool p2Passed = triX < this->m_player2->getRealPosition().x;
				
				if (p1Passed || p2Passed) {
					if (obj->m_objectID == 32) {
						this->m_player1->toggleGhostEffect(GhostType::Enabled);
						if (this->m_gameState.m_isDualMode) {
							this->m_player2->toggleGhostEffect(GhostType::Enabled);
						}
					}
					else {
						this->m_player1->toggleGhostEffect(GhostType::Disabled);
						if (this->m_gameState.m_isDualMode) {
							this->m_player2->toggleGhostEffect(GhostType::Disabled);
						}
					}
					i = m_fields->triggers.erase(i);
				}
				else {
					++i;
				}
			}
		}
	}
};


class $modify(PEIEEffectGameObject, EffectGameObject) {
	void triggerObject(GJBaseGameLayer* layer, int uniqueID, std::vector<int> const* remapKeys) {
		EffectGameObject::triggerObject(layer, uniqueID, remapKeys);
		if (LevelEditorLayer::get()) {
			if (this->m_objectID == 32) {
				layer->m_player1->toggleGhostEffect(GhostType::Enabled);
				if (layer->m_gameState.m_isDualMode) {
					layer->m_player2->toggleGhostEffect(GhostType::Enabled);
				}
			}
			if (this->m_objectID == 33) {
				layer->m_player1->toggleGhostEffect(GhostType::Disabled);
				if (layer->m_gameState.m_isDualMode) {
					layer->m_player2->toggleGhostEffect(GhostType::Disabled);
				}
			}
		}
	} // this handles "Touch Triggered" objects only. see the class above for everything else x_X
};


class $modify(PEIELevelEditorLayer, LevelEditorLayer) {
	void onPlaytest() {
		LevelEditorLayer::onPlaytest();
		FMODAudioEngine::get()->m_metering = true;
		FMODAudioEngine::get()->m_pulse1 = 0.1f;
		FMODAudioEngine::get()->m_pulse2 = 0.1f;
		FMODAudioEngine::get()->m_pulse3 = 0.0f;
	}
	
	void onStopPlaytest() {
		LevelEditorLayer::onStopPlaytest();
		FMODAudioEngine::get()->m_metering = false;
	}
};


class $modify(PEIEPlayerOject, PlayerObject) {
	static void onModify(auto& self) {
		if (Loader::get()->isModLoaded("eclipse.eclipse-menu")) {
			if (eclipse::config::getInternal<bool>("player.nowavetrailbehind", false)) {
				(void)self.setHookPriorityAfterPost("PlayerObject::activateStreak", "eclipse.eclipse-menu");
			}
		}
		else {
			(void)self.setHookPriorityPre("PlayerObject::activateStreak", Priority::Replace);
		}
	}
	
	struct Fields {
		bool isWaveReimagined;
	};
	
    void activateStreak() {
        if (!this->levelFlipping()) {
            if (!m_isHidden) {
                this->m_fadeOutStreak = true;
                this->m_regularTrail->resumeStroke();
                if (m_isDart) {
                    m_waveTrail->m_currentPoint = getPosition();
                    m_waveTrail->stopAllActions();
                    m_waveTrail->setOpacity(255);
					#ifdef GEODE_IS_WINDOWS
						m_waveTrail->m_drawStreak = true;
						m_waveTrail->updateStroke(0.0f);
					#else
						m_waveTrail->resumeStroke();
					#endif
                }
            }
        }
    } // basically 1:1 recreation from ghidra decompile, minus the "GameManger::get()->m_isEditor" check yayayaya
	
	bool init(int player, int ship, GJBaseGameLayer * gameLayer, cocos2d::CCLayer * layer, bool playLayer) {
		if (!PlayerObject::init(player, ship, gameLayer, layer, playLayer)) return false;
		if (Loader::get()->isModLoaded("itzar.wave-reimagined")) {
			m_fields->isWaveReimagined = true;
		}
		return true;
	}
	
    void playSpiderDashEffect(CCPoint from, CCPoint to) {
		PlayerObject::playSpiderDashEffect(from, to);
		// if i add the circle waves later, then i'll just replace the main function
		if (GJBaseGameLayer::get()->m_isEditor && !m_isHidden) {
			auto color = this->m_playerColor1;
			CCLayer* objectLayer = GJBaseGameLayer::get()->m_objectLayer;
		
			if (!m_swapColors) {
                color = this->m_playerColor2;
            }
		
			#if defined(GEODE_IS_MACOS) || defined(GEODE_IS_ANDROID)
				this->flashPlayer(0.3, 0.05, ccWHITE, ccWHITE); 
			#else
				this->m_flashMainColor = ccColor3B(255, 255, 255);
				this->m_flashSecondColor = ccColor3B(255, 255, 255);
				this->setColor(m_flashMainColor);
				this->setSecondColor(m_flashSecondColor);
				this->m_flashTime = m_totalTime;
				this->m_flashDuration = 0.3;
				this->m_flashDelay = 0.05;
			#endif
			
			this->m_spiderSprite->stopActionByTag(10);
			this->m_spiderSprite->setScale(0.4);
			CCScaleTo* scaleAction = CCScaleTo::create(0.45, 1.0);
			CCEaseElasticOut* scaleEasing = CCEaseElasticOut::create(scaleAction, 0.35);
			this->m_spiderSprite->runAction(scaleEasing);
			
			
			CCPoint difference = ccp(to.x - from.x, to.y - from.y);
			CCPoint spritePos;
			float spriteLength;
			CCSprite* spiderDashSprite = CCSprite::createWithSpriteFrameName("spiderDash_002.png");
			spiderDashSprite->setColor(color);
			objectLayer->addChild(spiderDashSprite, 40);
			spiderDashSprite->setBlendFunc({GL_SRC_ALPHA, GL_ONE});
			if (!m_isSideways) {
				spritePos.x = from.x;
				spritePos.y = (to.y - from.y) * 0.5 + from.y;
				spriteLength = std::abs(difference.y) + (m_vehicleSize * 30.f);
				if (from.y > to.y) {
					spiderDashSprite->setRotation(-90.f);
				}
				else {
					spiderDashSprite->setRotation(90.f);
				}	
			}
			else {
				spritePos.x = (to.x - from.x) * 0.5 + from.x;
				spritePos.y = from.y;
				spriteLength = std::abs(difference.x) + (m_vehicleSize * 30.f);
				if (from.x < to.x) {
					spiderDashSprite->setRotation(180.f);
				}
			}
			spiderDashSprite->setPosition(spritePos);
			CCSize size = spiderDashSprite->getContentSize();
			spiderDashSprite->setScaleX(spriteLength / size.width);
			spiderDashSprite->setScaleY(m_vehicleSize * 1.2);
			// it's funny because when making this i realized rob's code doesn't account for arrow triggers correctly
			// with his code, you'll see the sprite shifted to the right while sideways
			// here i have that fixed (i'm not replacing the function right now so idc)
			CCArray* frames = CCArray::create();
			for (int i = 1; i < 9; i++) {
				CCString* frameName = CCString::createWithFormat("spiderDash_%03d.png", i);
				CCSpriteFrame* frame = CCSpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName(frameName->getCString());
				frames->addObject(frame);
			}
			CCAnimation* spiderDashAnimation = CCAnimation::createWithSpriteFrames(frames, 0.04f);
			CCAnimate* spiderDashAnimate = CCAnimate::create(spiderDashAnimation);
			CCCallFunc* removeCall = CCCallFunc::create(spiderDashSprite, callfunc_selector(CCNode::removeMeAndCleanup));
			CCSequence* spiderDashSequence = CCSequence::create(spiderDashAnimate, removeCall, 0);
			spiderDashSprite->runAction(spiderDashSequence);
			if ((!m_isHidden) && (!m_isSpider || !m_isPlatformer)) {
				this->m_playerGroundParticles->resetSystem();
			}
		}
        return;
    } // not worrying about the circle waves for now
	
	void startDashing(DashRingObject* object) {
		PlayerObject::startDashing(object);
		if (GJBaseGameLayer::get()->m_isEditor && !m_isHidden) {
			#if defined(GEODE_IS_MACOS) || defined(GEODE_IS_ANDROID)
				this->flashPlayer(0.2, 0.1, ccWHITE, ccWHITE); 
			#else
				this->m_flashMainColor = ccColor3B(255, 255, 255);
				this->m_flashSecondColor = ccColor3B(255, 255, 255);
				this->setColor(m_flashMainColor);
				this->setSecondColor(m_flashSecondColor);
				this->m_flashTime = m_totalTime;
				this->m_flashDuration = 0.2;
				this->m_flashDelay = 0.1;
			#endif
		}
	}
	
	void update(float dt) {
        PlayerObject::update(dt);
		if (LevelEditorLayer::get()) {
			float pulse = FMODAudioEngine::get()->m_pulse1;
			if (m_fields->isWaveReimagined) {
				this->m_waveTrail->m_waveSize = pulse * m_vehicleSize;
			}
			else {
				this->m_waveTrail->m_waveSize = 10 * pulse * m_vehicleSize;
			}
		}
	}
};