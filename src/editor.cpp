#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

struct EditorDragItem { std::string key; CCNode* node; CCPoint origPos; };

class EditorTouchOverlay : public CCLayer {
public:
    bool m_active = false;
    std::vector<EditorDragItem>* m_items = nullptr;
    CCNode* m_draggedNode = nullptr;
    CCPoint m_touchOffset = {0, 0};
    std::function<void()> m_onUpdate;

    static EditorTouchOverlay* create(std::vector<EditorDragItem>* items, std::function<void()> onUpdate) {
        auto ret = new EditorTouchOverlay();
        if (ret && ret->init()) {
            ret->m_items = items;
            ret->m_onUpdate = onUpdate;
            ret->setTouchMode(kCCTouchesOneByOne);
            ret->setTouchPriority(-500);
            ret->setTouchEnabled(true);
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    CCRect getBounds(CCNode* node) {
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

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (!m_active || !m_items) return false;
        CCPoint tp = touch->getLocation();
        for (auto& item : *m_items) {
            if (item.node && item.node->isVisible() && this->getBounds(item.node).containsPoint(tp)) {
                m_draggedNode = item.node;
                m_touchOffset = ccpSub(item.node->getPosition(), item.node->getParent()->convertToNodeSpace(tp));
                return true;
            }
        }
        return false;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (m_active && m_draggedNode) {
            m_draggedNode->setPosition(ccpAdd(m_draggedNode->getParent()->convertToNodeSpace(touch->getLocation()), m_touchOffset));
            if (m_onUpdate) m_onUpdate();
        }
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override { m_draggedNode = nullptr; }
    void ccTouchCancelled(CCTouch*, CCEvent*) override { m_draggedNode = nullptr; }
};

class $modify(MoveUIEditorUI, EditorUI) {
    struct Fields {
        bool m_editMode = false;
        std::vector<EditorDragItem> m_items;
        CCDrawNode* m_highlightDraw = nullptr;
        EditorTouchOverlay* m_overlay = nullptr;
        CCMenuItemSpriteExtra* m_resetBtn = nullptr;
    };

    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel)) return false;
        this->collectEditorItems();
        this->loadEditorPositions();
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        m_fields->m_highlightDraw = CCDrawNode::create();
        this->addChild(m_fields->m_highlightDraw, 200);

        m_fields->m_overlay = EditorTouchOverlay::create(&m_fields->m_items, [this]() { this->updateHighlights(); });
        this->addChild(m_fields->m_overlay, 220);

        auto editSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn02_001.png");
        editSpr->setScale(0.6f);
        auto editBtn = CCMenuItemSpriteExtra::create(editSpr, this, menu_selector(MoveUIEditorUI::onToggleEditorEdit));

        auto resetSpr = CCSprite::createWithSpriteFrameName("GJ_replayBtn_001.png");
        resetSpr->setScale(0.45f);
        m_fields->m_resetBtn = CCMenuItemSpriteExtra::create(resetSpr, this, menu_selector(MoveUIEditorUI::onResetEditorUI));
        m_fields->m_resetBtn->setPosition({-30.f, 0.f});
        m_fields->m_resetBtn->setVisible(false);

        auto editMenu = CCMenu::create();
        editMenu->setPosition({winSize.width - 75.f, winSize.height - 22.f});
        editMenu->addChild(editBtn);
        editMenu->addChild(m_fields->m_resetBtn);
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
        for (const auto& item : m_fields->m_items) {
            if (item.node) {
                item.node->setPosition(item.origPos);
                mod->setSavedValue(item.key + "-x", item.origPos.x);
                mod->setSavedValue(item.key + "-y", item.origPos.y);
            }
        }
        this->updateHighlights();
        Notification::create("Move UI: Editor Sifirlandi!", NotificationIcon::Success)->show();
    }

    void onToggleEditorEdit(CCObject*) {
        m_fields->m_editMode = !m_fields->m_editMode;
        m_fields->m_overlay->m_active = m_fields->m_editMode;
        m_fields->m_resetBtn->setVisible(m_fields->m_editMode);
        this->updateHighlights();
        if (!m_fields->m_editMode) { this->saveEditorPositions(); Notification::create("Move UI: Editor Kaydedildi!", NotificationIcon::Success)->show(); }
        else { Notification::create("Move UI: Editor Panellerini Surukle!", NotificationIcon::Info)->show(); }
    }
};
