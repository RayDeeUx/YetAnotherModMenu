#include <Geode/modify/CharacterColorPage.hpp>
#include <Geode/modify/FMODAudioEngine.hpp>
#include <Geode/modify/GJGarageLayer.hpp>
#include <Geode/modify/GJShopLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include "Manager.hpp"
#include "Utils.hpp"

#define ML5_ICON_GALLERY_QUERY_SELECTOR_VARIANT_1 "ml5.icon-gallery/icon-gallery-menu > ml5.icon-gallery/Icon-Gallery-Button"
#define ML5_ICON_GALLERY_QUERY_SELECTOR_VARIANT_2 "ml5.icon-gallery/icon-gallery-menu > Icon-Gallery-Button"
#define ML5_ICON_GALLERY_QUERY_SELECTOR_VARIANT_3 "icon-gallery-menu > ml5.icon-gallery/Icon-Gallery-Button"
#define ML5_ICON_GALLERY_QUERY_SELECTOR_VARIANT_4 "icon-gallery-menu > Icon-Gallery-Button"
#define ML5_ICON_GALLERY_QUERY_SELECTOR_VARIANT_5 "ml5.icon-gallery/icon-gallery-menu > ml5.icon-gallery/icon-gallery-button"
#define ML5_ICON_GALLERY_QUERY_SELECTOR_VARIANT_6 "ml5.icon-gallery/icon-gallery-menu > icon-gallery-button"
#define ML5_ICON_GALLERY_QUERY_SELECTOR_VARIANT_7 "icon-gallery-menu > ml5.icon-gallery/icon-gallery-button"
#define ML5_ICON_GALLERY_QUERY_SELECTOR_VARIANT_8 "icon-gallery-menu > icon-gallery-button"

using namespace geode::prelude;

class GaragePopup final : public Popup {
	protected:
		bool init() override {
			const CCSize ws = CCDirector::get()->getWinSize();
			if (!geode::Popup::init(ws.width, ws.height)) return false;

			m_garageLayer = GJGarageLayer::node();
			if (!m_garageLayer) return false;
			m_garageLayer->setUserObject("from-pauselayer"_spr, CCBool::create(true));
			m_garageLayer->setUserFlag("from-pauselayer"_spr, true);

			if (auto iconGallery = typeinfo_cast<CCMenuItemSpriteExtra*>(m_garageLayer->querySelector(ML5_ICON_GALLERY_QUERY_SELECTOR_VARIANT_4))) {
				iconGallery->m_pfnSelector = nullptr;
				iconGallery->m_pListener = nullptr;
				iconGallery->addActivateCallback([](auto _) {
					FLAlertLayer::create("YetAnotherModMenu", "The Icon Gallery is unavailable. You're currently in a level.\n\nLa galeria de iconos no esta disponible. Estas dentro de un nivel.", "I Understand (Lo Entiendo)")->show();
				});
			}

			if (auto sog = typeinfo_cast<CCMenuItemSpriteExtra*>(m_garageLayer->querySelector("capeling.soggy-mod/soggy-menu > capeling.soggy-mod/soggy-button"))) {
				sog->m_pfnSelector = nullptr;
				sog->m_pListener = nullptr;
				sog->addActivateCallback([](auto _) {
					FLAlertLayer::create("YetAnotherModMenu", "You're currently in a level. Soggy Cat is waiting for you once you leave this level.", "I Understand")->show();
				});
			}

			this->addChild(m_garageLayer);
			this->setID("GaragePopup"_spr);
			this->setOpacity(0);
			this->m_mainLayer->setVisible(false);

			auto exitMenu = m_garageLayer->getChildByID("back-menu");
			if (!exitMenu) return false;
			if (auto closeBtn = static_cast<CCMenuItemSpriteExtra*>(exitMenu->getChildByID("back-button"))) {
				closeBtn->m_pfnSelector = menu_selector(GaragePopup::onClose);
				closeBtn->m_pListener = this;
			} else {
				return false;
			}

			this->setUserFlag("undefined0.draggable-popups/undraggable-popup", true);
			this->setUserFlag("chs000.customizepopupanimation/dont-animate", true);

			Manager::getSharedInstance()->isPauseShop = true;

			return true;
		}
		void transitionFinished() {
			Manager::getSharedInstance()->isPauseShop = false;
			this->removeMeAndCleanup();
			if (PauseLayer* pause = CCScene::get()->getChildByType<PauseLayer>(0)) {
				pause->setKeyboardEnabled(true);
				pause->setKeypadEnabled(true);
			}
		}
	public:
		static GaragePopup* create() {
			auto ret = new GaragePopup();
			if (ret && ret->init()) {
				ret->autorelease();
				return ret;
			}
			delete ret;
			return nullptr;
		}
		void onClose(CCObject* sender) override {
			this->setKeyboardEnabled(false);
			this->setKeypadEnabled(false);
			m_garageLayer->stopAllActions();
			m_garageLayer->runAction(CCSequence::createWithTwoActions(
				CCMoveTo::create(0.25, {0, CCDirector::sharedDirector()->getWinSize().height + 5}),
				CCCallFunc::create(this, callfunc_selector(GaragePopup::transitionFinished))
			));
		}
		void show() override {
			if (m_noElasticity) return Popup::show();
			m_noElasticity = true;
			Popup::show();
			m_mainLayer->setVisible(false);
			m_noElasticity = false;
			m_garageLayer->setPosition({0, CCDirector::sharedDirector()->getWinSize().height + 5});
			m_garageLayer->stopAllActions();
			m_garageLayer->runAction(CCEaseBounceOut::create(CCMoveTo::create(0.5, {0, 0})));
		}

		GJGarageLayer* m_garageLayer {};
};

class $modify(MyPauseLayer, PauseLayer) {
	void customSetup() {
		PauseLayer::customSetup();
		Manager::getSharedInstance()->originalSceneEnumValue = GameManager::get()->m_sceneEnum;
		CCNode* leftButtonMenu = this->getChildByIDRecursive("left-button-menu");
		if (!leftButtonMenu) return;
		#ifdef GEODE_IS_MOBILE
		Utils::addButtonToNode(leftButtonMenu, this, menu_selector(MyPauseLayer::onYAMMSettings));
		#endif
		if (!Utils::modEnabled() || !Manager::getSharedInstance()->garageInPauseMenu) return;
		CircleButtonSprite* buttonSprite = CircleButtonSprite::createWithSprite("iconKitBase.png"_spr, 1, CircleBaseColor::Cyan, CircleBaseSize::SmallAlt);
		buttonSprite->setID("garage-button-sprite"_spr);
		CCMenuItemSpriteExtra* button = CCMenuItemSpriteExtra::create(buttonSprite, this, menu_selector(MyPauseLayer::onYAMMGarage));
		button->setID("garage-button"_spr);
		leftButtonMenu->addChild(button);
		leftButtonMenu->updateLayout();
	}
	#ifdef GEODE_IS_MOBILE
	void onYAMMSettings(CCObject*) { Utils::openSettings(); }
	#endif
	void onYAMMGarage(CCObject*) {
		if (!Utils::modEnabled() || !Manager::getSharedInstance()->garageInPauseMenu) return;
		if (GaragePopup* garage = GaragePopup::create()) {
			garage->show();
			this->setKeyboardEnabled(false);
			this->setKeypadEnabled(false);
			GameManager::get()->m_sceneEnum = Manager::getSharedInstance()->originalSceneEnumValue;
		} else {
			FLAlertLayer::create("Oh no!", "You're unable to access the Icon Kit!", "Close")->show();
		}
	}
};

class $modify(MyGJGarageLayer, GJGarageLayer) {
	static void onModify(auto& self) {
		(void) self.setHookPriority("GJGarageLayer::onShop", Priority::Replace);
		(void) self.setHookPriority("GJGarageLayer::onSelect", -3999);
	}
	void onShop(CCObject *sender) {
		if (!Utils::modEnabled() || !Manager::getSharedInstance()->garageInPauseMenu || !PlayLayer::get() || !this->getUserObject("from-pauselayer"_spr)) return GJGarageLayer::onShop(sender);
		FLAlertLayer::create("YetAnotherModMenu", "You're in a level, so you're unable to access the Shop!", "I Understand")->show();
	}
	void onSelect(CCObject* sender) {
		GJGarageLayer::onSelect(sender);
		const auto pl = PlayLayer::get();
		if (!Utils::modEnabled() || !Manager::getSharedInstance()->garageInPauseMenu || !pl || !this->getUserObject("from-pauselayer"_spr)) return;
		PlayerObject* playerToModify = Utils::getSelectedPlayerObjectToModify();
		if (!playerToModify) return;
		// sure, playerToModify->m_iconSprite->getScale() could be .6f in other scenarios,
		// but the only time it's used is if playerToModify->m_isShip is true at all, so this is fine
		// thank you alphalaneous for the decomp insight
		const bool isJetpack = playerToModify->m_iconSprite && playerToModify->m_iconSprite->getScale() == .6f;
		playerToModify->updateGlowColor();
		GameManager* gm = GameManager::get();
		const int iconID = sender->getTag();
		switch (m_selectedIconType) {
			default: return;
			case IconType::Ship:
				if (playerToModify->m_isShip && !isJetpack) playerToModify->updatePlayerShipFrame(iconID);
				return;
			case IconType::Ball:
				if (playerToModify->m_isBall) playerToModify->updatePlayerRollFrame(iconID);
				return;
			case IconType::Ufo:
				if (playerToModify->m_isBird) playerToModify->updatePlayerBirdFrame(iconID);
				return;
			case IconType::Wave:
				if (playerToModify->m_isDart) playerToModify->updatePlayerDartFrame(iconID);
				return;
			case IconType::Robot:
				if (playerToModify->m_isRobot) playerToModify->updatePlayerRobotFrame(iconID);
				return;
			case IconType::Spider:
				if (playerToModify->m_isSpider) playerToModify->updatePlayerSpiderFrame(iconID);
				return;
			case IconType::Swing:
				if (playerToModify->m_isSwing) playerToModify->updatePlayerSwingFrame(iconID);
				return;
			case IconType::Jetpack:
				if (playerToModify->m_isShip && isJetpack) playerToModify->updatePlayerJetpackFrame(iconID);
				return;
			case IconType::Cube:
				if (playerToModify->m_isBall || playerToModify->m_isDart || playerToModify->m_isRobot || playerToModify->m_isSpider || playerToModify->m_isSwing) return;
				return playerToModify->updatePlayerFrame(iconID);
			case IconType::DeathEffect:
				return gm->loadDeathEffect(iconID);
			case IconType::ShipFire:
				if (playerToModify->m_isShip && !isJetpack) playerToModify->m_shipStreakType = static_cast<ShipStreak>(iconID);
				return;
			// can i be real with yall for a second here? i lowk dont know what the fuck i was (and/or am) doing here, but it seems to work i guess?
			// [pretty sure part of this was me re-reading how jasmine did it for more icons]
			case IconType::Special:
				const bool isAlwaysShow = iconID == 5 || iconID == 6;
				const bool isImage = iconID == 2 || iconID == 7;
				playerToModify->resetStreak();
				playerToModify->m_playerStreak = iconID;
				playerToModify->setupStreak();
				playerToModify->m_alwaysShowStreak = isAlwaysShow;
				if (!isImage) {
					playerToModify->m_regularTrail->setColor(gm->colorForIdx(gm->m_playerColor2.value()));
				}
				if (isAlwaysShow || playerToModify->isFlying()) {
					playerToModify->m_regularTrail->resumeStroke();
				}
				return;
		}
	}
	// it just dawned on me i should've been hooking this all along ;-; im such a fraud
	void onToggleItem(CCObject* sender) {
		GJGarageLayer::onToggleItem(sender);
		const auto pl = PlayLayer::get();
		if (!Utils::modEnabled() || !Manager::getSharedInstance()->garageInPauseMenu || !pl || !this->getUserObject("from-pauselayer"_spr)) return;
		// i have no idea if separate dual icons ever tracks animations separately for robot/spider animations and i'm not taking the risk of finding out the hard way
		PlayerObject* playerOne = pl->m_player1;
		PlayerObject* playerTwo = pl->m_player2;
		if (!playerOne || !playerTwo) return;
		const int animationID = sender->getTag();
		if (animationID < 18 || animationID > 20) return; // focus on the three anims for now
		const bool wasAnimationIDEnabled = GameStatsManager::get()->isItemEnabled(UnlockType::GJItem, animationID);
		switch (animationID) {
			default: return;
			case 18: {
				playerOne->m_robotAnimation1Enabled = wasAnimationIDEnabled;
				playerTwo->m_robotAnimation1Enabled = wasAnimationIDEnabled;
				return;
			}
			case 19: {
				playerOne->m_robotAnimation2Enabled = wasAnimationIDEnabled;
				playerTwo->m_robotAnimation2Enabled = wasAnimationIDEnabled;
				return;
			}
			case 20: {
				playerOne->m_spiderAnimationEnabled = wasAnimationIDEnabled;
				playerTwo->m_spiderAnimationEnabled = wasAnimationIDEnabled;
				return;
			}
		}
	}
};

class $modify(MyCharacterColorPage, CharacterColorPage) {
	static void onModify(auto& self) {
		(void) self.setHookPriority("CharacterColorPage::onPlayerColor", -3999);
		(void) self.setHookPriority("CharacterColorPage::toggleGlow", -3999);
	}
	void onPlayerColor(CCObject* sender) {
		CharacterColorPage::onPlayerColor(sender);
		if (!Utils::modEnabled() || !Manager::getSharedInstance()->garageInPauseMenu || !PlayLayer::get()) return;
		PlayerObject* playerToModify = Utils::getSelectedPlayerObjectToModify();
		if (!playerToModify) return;
		const auto color = GameManager::get()->colorForIdx(sender->getTag());
		switch (m_colorMode) {
			default: return;
			case 0: return playerToModify->setColor(color);
			case 1:
				if (playerToModify->m_playerStreak == 5 || playerToModify->m_playerStreak == 6) playerToModify->m_regularTrail->setColor(color);
				return playerToModify->setSecondColor(color);
			case 2:
				playerToModify->enableCustomGlowColor(color);
				return playerToModify->updateGlowColor();
		}
	}
	void toggleGlow(CCObject* sender) {
		CharacterColorPage::toggleGlow(sender);
		if (!Utils::modEnabled() || !Manager::getSharedInstance()->garageInPauseMenu || !PlayLayer::get()) return;
		PlayerObject* playerToModify = Utils::getSelectedPlayerObjectToModify();
		if (!playerToModify) return;
		playerToModify->m_hasGlow = static_cast<CCMenuItemToggler*>(sender)->isToggled();
		playerToModify->updatePlayerGlow();
	}
};
