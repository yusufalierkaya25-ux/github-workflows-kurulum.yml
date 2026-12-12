#include <Geode/modify/EditorUI.hpp>
#include "overlay.hpp"

class $modify(MoveUIEditorUI, EditorUI) {
    struct Fields {
        bool m_editMode = false;
        std::vector<DragItem> m_items;
        CCDrawNode* m_highlightDraw = nullptr;
        UITouchOverlay* m_overlay = nullptr;
        CCMenuItemSpriteExtra* m_resetBtn = nullptr;
        CCMenuItemSpriteExtra* m_creatorBtn = nullptr;
        CCMenuItemSpriteExtra* m_homeBtn = nullptr;
    };

    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel)) return false;
        this->collectEditorItems();
        this->loadEditorPositions();
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        m_fields->m_highlightDraw = CCDrawNode::create();
        this->addChild(m_fields->m_highlightDraw, 200);

        m_fields->m_overlay = UITouchOverlay::create(&m_fields->m_items, true, [this]() { this->updateHighlights(); });
        this->addChild(m_fields->m_overlay, 220);

        auto editSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn02_001.png");
        editSpr->setScale(0.6f);
        auto editBtn = CCMenuItemSpriteExtra::create(editSpr, this, menu_selector(MoveUIEditorUI::onToggleEditorEdit));

        auto resetSpr = CCSprite::createWithSpriteFrameName("GJ_replayBtn_001.png");
        resetSpr->setScale(0.45f);
        m_fields->m_resetBtn = CCMenuItemSpriteExtra::create(resetSpr, this, menu_selector(MoveUIEditorUI::onResetEditorUI));
        m_fields->m_resetBtn->setPosition({-32.f, 0.f});
        m_fields->m_resetBtn->setVisible(false);

        auto creatorSpr = CCSprite::createWithSpriteFrameName("GJ_creatorBtn_001.png");
        creatorSpr->setScale(0.36f);
        m_fields->m_creatorBtn = CCMenuItemSpriteExtra::create(creatorSpr, this, menu_selector(MoveUIEditorUI::onGoCreatorLayer));
        m_fields->m_creatorBtn->setPosition({-64.f, 0.f});
        m_fields->m_creatorBtn->setVisible(false);

        auto homeSpr = CCSprite::createWithSpriteFrameName("GJ_homeBtn_001.png");
        homeSpr->setScale(0.52f);
        m_fields->m_homeBtn = CCMenuItemSpriteExtra::create(homeSpr, this, menu_selector(MoveUIEditorUI::onGoMainLayer));
        m_fields->m_homeBtn->setPosition({-96.f, 0.f});
        m_fields->m_homeBtn->setVisible(false);

        auto editMenu = CCMenu::create();
        editMenu->setPosition({winSize.width - 75.f, winSize.height - 22.f});
        editMenu->addChild(editBtn);
        editMenu->addChild(m_fields->m_resetBtn);
        editMenu->addChild(m_fields->m_creatorBtn);
        editMenu->addChild(m_fields->m_homeBtn);
        editMenu->setTouchPriority(-600);
        editMenu->setID("move-ui-editor-menu"_spr);
        this->addChild(editMenu, 250);
        return true;
    }

    void collectEditorItems() {
        m_fields->m_items.clear();
        for (const auto& id : {"toolbar-categories-menu", "toolbar-toggles-menu", "undo-menu", "zoom-menu", "playtest-menu", "playback-menu", "layer-menu", "editor-buttons-menu"})
            if (auto node = this->getChildByID(id)) m_fields->m_items.push_back({"editor/" + std::string(id), node, node->getPosition()});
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

    void loadEditorPositions() {
        auto mod = Mod::get();
        for (const auto& item : m_fields->m_items)
            if (item.node && mod->hasSavedValue(item.key + "-x") && mod->hasSavedValue(item.key + "-y"))
                item.node->setPosition({mod->getSavedValue<float>(item.key + "-x"), mod->getSavedValue<float>(item.key + "-y")});
    }

    void saveEditorPositions() {
        auto mod = Mod::get();
        for (const auto& item : m_fields->m_items)
            if (item.node) { mod->setSavedValue(item.key + "-x", item.node->getPositionX()); mod->setSavedValue(item.key + "-y", item.node->getPositionY()); }
    }

    void onResetEditorUI(CCObject*) {
        auto mod = Mod::get();
        for (const auto& item : m_fields->m_items)
            if (item.node) { item.node->setPosition(item.origPos); mod->setSavedValue(item.key + "-x", item.origPos.x); mod->setSavedValue(item.key + "-y", item.origPos.y); }
        this->updateHighlights();
        Notification::create("Move UI: Editor Sifirlandi!", NotificationIcon::Success)->show();
    }

    void onGoCreatorLayer(CCObject*) { this->saveEditorPositions(); CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.5f, CreatorLayer::scene())); }
    void onGoMainLayer(CCObject*) { this->saveEditorPositions(); CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.5f, MenuLayer::scene(false))); }

    void onToggleEditorEdit(CCObject*) {
        m_fields->m_editMode = !m_fields->m_editMode;
        m_fields->m_overlay->m_active = m_fields->m_editMode;
        m_fields->m_resetBtn->setVisible(m_fields->m_editMode);
        m_fields->m_creatorBtn->setVisible(m_fields->m_editMode);
        m_fields->m_homeBtn->setVisible(m_fields->m_editMode);
        this->updateHighlights();
        if (!m_fields->m_editMode) { this->saveEditorPositions(); Notification::create("Move UI: Editor Kaydedildi!", NotificationIcon::Success)->show(); }
        else { Notification::create("Move UI: Editor Panellerini Surukle!", NotificationIcon::Info)->show(); }
    }
};
