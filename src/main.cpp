#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

struct MenuDragItem { std::string key; CCNode* node; };

class $modify(MoveUIMenuLayer, MenuLayer) {
    struct Fields {
        bool m_editMode = false;
        std::vector<MenuDragItem> m_items;
        CCNode* m_draggedNode = nullptr;
        CCPoint m_touchOffset = {0, 0};
        CCLabelBMFont* m_statusLabel = nullptr;
        CCDrawNode* m_highlightDraw = nullptr;
    };

    bool init() {
        if (!MenuLayer::init()) return false;
        this->collectEditableItems();
        this->loadUIPositions();
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto editSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn02_001.png");
        editSpr->setScale(0.75f);
        auto editBtn = CCMenuItemSpriteExtra::create(editSpr, this, menu_selector(MoveUIMenuLayer::onToggleEditMode));

        auto editMenu = CCMenu::create();
        float btnX = winSize.width - 28.f, btnY = winSize.height - 85.f;
        if (auto rightMenu = this->getChildByID("right-side-menu")) {
            btnX = rightMenu->getPositionX();
            btnY = rightMenu->getPositionY() + (rightMenu->getScaledContentSize().height / 2.f) + 28.f;
            if (btnY > winSize.height - 25.f) btnY = winSize.height - 28.f;
        }
        editMenu->setPosition({btnX, btnY});
        editMenu->addChild(editBtn);
        editMenu->setID("move-ui-menu"_spr);
        this->addChild(editMenu, 200);

        m_fields->m_statusLabel = CCLabelBMFont::create("Move UI Acik: Dugmeleri Surukle", "goldFont.fnt");
        m_fields->m_statusLabel->setScale(0.55f);
        m_fields->m_statusLabel->setPosition({winSize.width / 2.f, winSize.height - 20.f});
        m_fields->m_statusLabel->setVisible(false);
        this->addChild(m_fields->m_statusLabel, 200);

        m_fields->m_highlightDraw = CCDrawNode::create();
        this->addChild(m_fields->m_highlightDraw, 150);
        this->setTouchEnabled(true);
        return true;
    }

    void registerWithTouchDispatcher() override {
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -120, true);
    }

    std::vector<std::string> getMenuIDs() {
        return {"main-menu", "bottom-menu", "right-side-menu", "social-media-menu", "profile-menu"};
    }

    void collectEditableItems() {
        m_fields->m_items.clear();
        for (const auto& menuId : this->getMenuIDs()) {
            if (auto menu = typeinfo_cast<CCMenu*>(this->getChildByID(menuId))) {
                menu->setLayout(nullptr);
                if (auto children = menu->getChildren()) {
                    for (unsigned int i = 0; i < children->count(); i++) {
                        if (auto btn = typeinfo_cast<CCNode*>(children->objectAtIndex(i))) {
                            if (!btn->isVisible()) continue;
                            std::string id = btn->getID().empty() ? ("item-" + std::to_string(i)) : btn->getID();
                            m_fields->m_items.push_back({"menu/" + menuId + "/" + id, btn});
                        }
                    }
                }
            }
        }
        for (const auto& extraId : {"player-username", "main-title"}) {
            if (auto node = this->getChildByID(extraId)) m_fields->m_items.push_back({"menu/" + std::string(extraId), node});
        }
    }

    CCRect getNodeWorldBounds(CCNode* node) {
        CCPoint wp = node->getParent()->convertToWorldSpace(node->getPosition());
        CCSize s = node->getScaledContentSize();
        float w = std::max(s.width, 32.f), h = std::max(s.height, 32.f);
        return CCRectMake(wp.x - w / 2.f - 4.f, wp.y - h / 2.f - 4.f, w + 8.f, h + 8.f);
    }

    void updateHighlights() {
        m_fields->m_highlightDraw->clear();
        if (!m_fields->m_editMode) return;
        for (const auto& item : m_fields->m_items) {
            if (!item.node || !item.node->isVisible()) continue;
            CCRect r = this->getNodeWorldBounds(item.node);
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

    void onToggleEditMode(CCObject*) {
        m_fields->m_editMode = !m_fields->m_editMode;
        m_fields->m_statusLabel->setVisible(m_fields->m_editMode);
        for (const auto& menuId : this->getMenuIDs())
            if (auto menu = typeinfo_cast<CCMenu*>(this->getChildByID(menuId))) menu->setEnabled(!m_fields->m_editMode);
        this->updateHighlights();
        if (!m_fields->m_editMode) { this->saveUIPositions(); Notification::create("Move UI: Menu Kaydedildi!", NotificationIcon::Success)->show(); }
        else { Notification::create("Move UI: Dugmeleri Surukle!", NotificationIcon::Info)->show(); }
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        if (!m_fields->m_editMode) return false;
        CCPoint tp = touch->getLocation();
        for (const auto& item : m_fields->m_items) {
            if (item.node && item.node->isVisible() && this->getNodeWorldBounds(item.node).containsPoint(tp)) {
                m_fields->m_draggedNode = item.node;
                m_fields->m_touchOffset = ccpSub(item.node->getPosition(), item.node->getParent()->convertToNodeSpace(tp));
                return true;
            }
        }
        return false;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        if (m_fields->m_editMode && m_fields->m_draggedNode) {
            m_fields->m_draggedNode->setPosition(ccpAdd(m_fields->m_draggedNode->getParent()->convertToNodeSpace(touch->getLocation()), m_fields->m_touchOffset));
            this->updateHighlights();
        }
    }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) override { m_fields->m_draggedNode = nullptr; }
};
#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

struct EditorDragItem { std::string key; CCNode* node; };

class $modify(MoveUIEditorUI, EditorUI) {
    struct Fields {
        bool m_editMode = false;
        std::vector<EditorDragItem> m_items;
        CCNode* m_draggedNode = nullptr;
        CCPoint m_touchOffset = {0, 0};
        CCDrawNode* m_highlightDraw = nullptr;
    };

    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel)) return false;
        this->collectEditorItems();
        this->loadEditorPositions();
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto editSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn02_001.png");
        editSpr->setScale(0.6f);
        auto editBtn = CCMenuItemSpriteExtra::create(editSpr, this, menu_selector(MoveUIEditorUI::onToggleEditorEdit));

        auto editMenu = CCMenu::create();
        editMenu->setPosition({winSize.width - 75.f, winSize.height - 22.f});
        editMenu->addChild(editBtn);
        editMenu->setID("move-ui-editor-menu"_spr);
        this->addChild(editMenu, 250);

        m_fields->m_highlightDraw = CCDrawNode::create();
        this->addChild(m_fields->m_highlightDraw, 200);
        return true;
    }

    void collectEditorItems() {
        m_fields->m_items.clear();
        for (const auto& id : {"toolbar-categories-menu", "toolbar-toggles-menu", "undo-menu", "zoom-menu", "playtest-menu", "playback-menu", "layer-menu", "editor-buttons-menu"})
            if (auto node = this->getChildByID(id)) m_fields->m_items.push_back({"editor/" + std::string(id), node});
    }

    CCRect getEditorBounds(CCNode* node) {
        auto children = node->getChildren();
        if (!children || children->count() == 0) {
            CCPoint wp = node->getParent()->convertToWorldSpace(node->getPosition());
            return CCRectMake(wp.x - 30.f, wp.y - 25.f, 60.f, 50.f);
        }
        float minX = 99999.f, minY = 99999.f, maxX = -99999.f, maxY = -99999.f;
        for (unsigned int i = 0; i < children->count(); i++) {
            auto c = static_cast<CCNode*>(children->objectAtIndex(i));
            if (!c->isVisible()) continue;
            CCPoint wp = node->convertToWorldSpace(c->getPosition());
            CCSize s = c->getScaledContentSize();
            minX = std::min(minX, wp.x - std::max(s.width, 28.f) / 2.f);
            minY = std::min(minY, wp.y - std::max(s.height, 28.f) / 2.f);
            maxX = std::max(maxX, wp.x + std::max(s.width, 28.f) / 2.f);
            maxY = std::max(maxY, wp.y + std::max(s.height, 28.f) / 2.f);
        }
        return CCRectMake(minX - 6.f, minY - 6.f, (maxX - minX) + 12.f, (maxY - minY) + 12.f);
    }

    void updateHighlights() {
        m_fields->m_highlightDraw->clear();
        if (!m_fields->m_editMode) return;
        for (const auto& item : m_fields->m_items) {
            if (!item.node || !item.node->isVisible()) continue;
            CCRect r = this->getEditorBounds(item.node);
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

    void onToggleEditorEdit(CCObject*) {
        m_fields->m_editMode = !m_fields->m_editMode;
        for (const auto& item : m_fields->m_items)
            if (auto menu = typeinfo_cast<CCMenu*>(item.node)) menu->setEnabled(!m_fields->m_editMode);
        this->updateHighlights();
        if (!m_fields->m_editMode) { this->saveEditorPositions(); Notification::create("Move UI: Editor Kaydedildi!", NotificationIcon::Success)->show(); }
        else { Notification::create("Move UI: Editor Panellerini Surukle!", NotificationIcon::Info)->show(); }
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        if (!m_fields->m_editMode) return EditorUI::ccTouchBegan(touch, event);
        CCPoint tp = touch->getLocation();
        for (const auto& item : m_fields->m_items) {
            if (item.node && item.node->isVisible() && this->getEditorBounds(item.node).containsPoint(tp)) {
                m_fields->m_draggedNode = item.node;
                m_fields->m_touchOffset = ccpSub(item.node->getPosition(), item.node->getParent()->convertToNodeSpace(tp));
                return true;
            }
        }
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        if (m_fields->m_editMode && m_fields->m_draggedNode) {
            m_fields->m_draggedNode->setPosition(ccpAdd(m_fields->m_draggedNode->getParent()->convertToNodeSpace(touch->getLocation()), m_fields->m_touchOffset));
            this->updateHighlights();
            return;
        }
        EditorUI::ccTouchMoved(touch, event);
    }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
        if (m_fields->m_editMode) { m_fields->m_draggedNode = nullptr; return; }
        EditorUI::ccTouchEnded(touch, event);
    }
};
