#include <Geode/modify/MenuLayer.hpp>
#include "overlay.hpp"

class $modify(MoveUIMenuLayer, MenuLayer) {
    struct Fields {
        bool m_editMode = false;
        std::vector<DragItem> m_items;
        CCLabelBMFont* m_statusLabel = nullptr;
        CCDrawNode* m_highlightDraw = nullptr;
        UITouchOverlay* m_overlay = nullptr;
        CCMenuItemSpriteExtra* m_resetBtn = nullptr;
        CCMenuItemSpriteExtra* m_creatorBtn = nullptr;
        CCMenuItemSpriteExtra* m_homeBtn = nullptr;
    };

    bool init() {
        if (!MenuLayer::init()) return false;
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        m_fields->m_highlightDraw = CCDrawNode::create();
        this->addChild(m_fields->m_highlightDraw, 150);

        m_fields->m_overlay = UITouchOverlay::create(&m_fields->m_items, false, [this]() { this->updateHighlights(); });
        this->addChild(m_fields->m_overlay, 180);

        auto editSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn02_001.png");
        editSpr->setScale(0.75f);
        auto editBtn = CCMenuItemSpriteExtra::create(editSpr, this, menu_selector(MoveUIMenuLayer::onToggleEditMode));

        auto resetSpr = CCSprite::createWithSpriteFrameName("GJ_replayBtn_001.png");
        resetSpr->setScale(0.55f);
        m_fields->m_resetBtn = CCMenuItemSpriteExtra::create(resetSpr, this, menu_selector(MoveUIMenuLayer::onResetUI));
        m_fields->m_resetBtn->setPosition({-38.f, 0.f});
        m_fields->m_resetBtn->setVisible(false);

        auto creatorSpr = CCSprite::createWithSpriteFrameName("GJ_creatorBtn_001.png");
        creatorSpr->setScale(0.45f);
        m_fields->m_creatorBtn = CCMenuItemSpriteExtra::create(creatorSpr, this, menu_selector(MoveUIMenuLayer::onGoCreatorLayer));
        m_fields->m_creatorBtn->setPosition({-76.f, 0.f});
        m_fields->m_creatorBtn->setVisible(false);

        auto homeSpr = CCSprite::createWithSpriteFrameName("GJ_homeBtn_001.png");
        homeSpr->setScale(0.65f);
        m_fields->m_homeBtn = CCMenuItemSpriteExtra::create(homeSpr, this, menu_selector(MoveUIMenuLayer::onGoMainLayer));
        m_fields->m_homeBtn->setPosition({-114.f, 0.f});
        m_fields->m_homeBtn->setVisible(false);

        auto editMenu = CCMenu::create();
        float btnX = winSize.width - 28.f, btnY = winSize.height - 85.f;
        if (auto rightMenu = this->getChildByID("right-side-menu")) {
            btnX = rightMenu->getPositionX();
            btnY = rightMenu->getPositionY() + (rightMenu->getScaledContentSize().height / 2.f) + 28.f;
            if (btnY > winSize.height - 25.f) btnY = winSize.height - 28.f;
        }
        editMenu->setPosition({btnX, btnY});
        editMenu->addChild(editBtn);
        editMenu->addChild(m_fields->m_resetBtn);
        editMenu->addChild(m_fields->m_creatorBtn);
        editMenu->addChild(m_fields->m_homeBtn);
        editMenu->setTouchPriority(-600);
        editMenu->setID("move-ui-menu"_spr);
        this->addChild(editMenu, 250);

        m_fields->m_statusLabel = CCLabelBMFont::create("Move UI Acik: Dugmeleri Surukle", "goldFont.fnt");
        m_fields->m_statusLabel->setScale(0.55f);
        m_fields->m_statusLabel->setPosition({winSize.width / 2.f, winSize.height - 20.f});
        m_fields->m_statusLabel->setVisible(false);
        this->addChild(m_fields->m_statusLabel, 250);

        this->collectEditableItems();
        this->loadUIPositions();
        this->scheduleOnce(schedule_selector(MoveUIMenuLayer::onDelayedCollect), 0.05f);
        return true;
    }

    void onDelayedCollect(float) { this->collectEditableItems(); this->loadUIPositions(); }

    void collectEditableItems() {
        std::unordered_map<std::string, CCPoint> oldOrig;
        for (const auto& it : m_fields->m_items) oldOrig[it.key] = it.origPos;
        m_fields->m_items.clear();

        if (auto layerChildren = this->getChildren()) {
            for (unsigned int m = 0; m < layerChildren->count(); m++) {
                auto menu = typeinfo_cast<CCMenu*>(layerChildren->objectAtIndex(m));
                if (!menu || std::string(menu->getID()) == "move-ui-menu"_spr) continue;
                std::string menuId = std::string(menu->getID());
                if (menuId.empty()) menuId = "custom-menu-" + std::to_string(m);

                if (menu->getLayout()) {
                    menu->updateLayout();
                    std::vector<std::pair<CCNode*, CCPoint>> cached;
                    if (auto children = menu->getChildren()) {
                        for (unsigned int i = 0; i < children->count(); i++)
                            if (auto btn = typeinfo_cast<CCNode*>(children->objectAtIndex(i)))
                                if (btn->isVisible()) cached.push_back({btn, btn->getPosition()});
                    }
                    menu->setLayout(nullptr);
                    for (auto& p : cached) p.first->setPosition(p.second);
                }

                if (auto children = menu->getChildren()) {
                    for (unsigned int i = 0; i < children->count(); i++) {
                        if (auto btn = typeinfo_cast<CCNode*>(children->objectAtIndex(i))) {
                            if (!btn->isVisible()) continue;
                            std::string id = std::string(btn->getID());
                            if (id.empty()) id = "item-" + std::to_string(i);
                            std::string key = "menu/" + menuId + "/" + id;
                            m_fields->m_items.push_back({key, btn, oldOrig.count(key) ? oldOrig[key] : btn->getPosition()});
                        }
                    }
                }
            }
        }
        for (const auto& extraId : {"player-username", "main-title"}) {
            if (auto node = this->getChildByID(extraId)) {
                std::string key = "menu/" + std::string(extraId);
                m_fields->m_items.push_back({key, node, oldOrig.count(key) ? oldOrig[key] : node->getPosition()});
            }
        }
    }

    void updateHighlights() {
        m_fields->m_highlightDraw->clear();
        if (!m_fields->m_editMode) return;
        for (const auto& item : m_fields->m_items) {
            if (!item.node || !item.node->isVisible()) continue;
            CCRect r = m_fields->m_overlay->getBounds(item.node);
            CCPoint v[4] = {{r.getMinX(), r.getMinY()}, {r.getMinX(), r.getMaxY()}, {r.getMaxX(), r.getMaxY()}, {r.getMaxX(), r.getMinY()}};
            m_fields->m_highlightDraw->drawPolygon(v, 4, ccc4f(0.f, 1.f, 0.f, 0.15f), 1.5f, ccc4f(0.f, 1.f, 0.f, 0.85f));
        }
    }

    void loadUIPositions() {
        auto mod = Mod::get();
        for (const auto& item : m_fields->m_items)
            if (item.node && mod->hasSavedValue(item.key + "-x") && mod->hasSavedValue(item.key + "-y"))
                item.node->setPosition({mod->getSavedValue<float>(item.key + "-x"), mod->getSavedValue<float>(item.key + "-y")});
    }

    void saveUIPositions() {
        auto mod = Mod::get();
        for (const auto& item : m_fields->m_items)
            if (item.node) { mod->setSavedValue(item.key + "-x", item.node->getPositionX()); mod->setSavedValue(item.key + "-y", item.node->getPositionY()); }
    }

    void onResetUI(CCObject*) {
        auto mod = Mod::get();
        for (const auto& item : m_fields->m_items)
            if (item.node) { item.node->setPosition(item.origPos); mod->setSavedValue(item.key + "-x", item.origPos.x); mod->setSavedValue(item.key + "-y", item.origPos.y); }
        this->updateHighlights();
        Notification::create("Move UI: Ana Menu Sifirlandi!", NotificationIcon::Success)->show();
    }

    void onGoCreatorLayer(CCObject*) { this->saveUIPositions(); CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.5f, CreatorLayer::scene())); }
    void onGoMainLayer(CCObject*) { this->saveUIPositions(); CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.5f, MenuLayer::scene(false))); }

    void onToggleEditMode(CCObject*) {
        m_fields->m_editMode = !m_fields->m_editMode;
        if (m_fields->m_editMode) this->collectEditableItems();
        m_fields->m_overlay->m_active = m_fields->m_editMode;
        m_fields->m_statusLabel->setVisible(m_fields->m_editMode);
        m_fields->m_resetBtn->setVisible(m_fields->m_editMode);
        m_fields->m_creatorBtn->setVisible(m_fields->m_editMode);
        m_fields->m_homeBtn->setVisible(m_fields->m_editMode);
        this->updateHighlights();
        if (!m_fields->m_editMode) { this->saveUIPositions(); Notification::create("Move UI: Menu Kaydedildi!", NotificationIcon::Success)->show(); }
        else { Notification::create("Move UI: Dugmeleri Surukle!", NotificationIcon::Info)->show(); }
    }
};
