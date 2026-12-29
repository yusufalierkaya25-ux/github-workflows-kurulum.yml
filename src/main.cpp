#include <Geode/modify/MenuLayer.hpp>
#include "overlay.hpp"

class $modify(MoveUIMenuLayer, MenuLayer) {
    struct Fields {
        bool m_editMode = false;
        bool m_showHitboxes = true;
        std::vector<DragItem> m_items;
        std::vector<std::string> m_hiddenStack;
        CCLabelBMFont* m_statusLabel = nullptr;
        CCDrawNode* m_highlightDraw = nullptr;
        UITouchOverlay* m_overlay = nullptr;
        CCMenuItemSpriteExtra* m_resetBtn = nullptr;
        CCMenuItemSpriteExtra* m_hitboxBtn = nullptr;
        CCMenuItemToggler* m_visToggleBtn = nullptr;
    };

    bool init() {
        if (!MenuLayer::init()) return false;
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        m_fields->m_highlightDraw = CCDrawNode::create();
        this->addChild(m_fields->m_highlightDraw, 150);

        m_fields->m_overlay = UITouchOverlay::create(
            &m_fields->m_items, false,
            [this]() { this->updateHighlights(); },
            [this](DragItem* sel) {
                if (m_fields->m_visToggleBtn && sel && sel->node)
                    m_fields->m_visToggleBtn->toggle(!sel->node->isVisible());
            },
            [this](CCNode* dragged, CCPoint delta) {
                this->moveLinkedProfileNodes(dragged, delta);
            }
        );
        this->addChild(m_fields->m_overlay, 180);

        auto editSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn02_001.png");
        editSpr->setScale(0.75f);
        auto editBtn = CCMenuItemSpriteExtra::create(editSpr, this, menu_selector(MoveUIMenuLayer::onToggleEditMode));

        auto resetSpr = CCSprite::createWithSpriteFrameName("GJ_replayBtn_001.png");
        resetSpr->setScale(0.55f);
        m_fields->m_resetBtn = CCMenuItemSpriteExtra::create(resetSpr, this, menu_selector(MoveUIMenuLayer::onResetUI));
        m_fields->m_resetBtn->setPosition({-38.f, 0.f});
        m_fields->m_resetBtn->setVisible(false);

        auto hitboxSpr = CCSprite::createWithSpriteFrameName("edit_eRotateBtn_001.png");
        hitboxSpr->setColor({0, 255, 80});
        hitboxSpr->setScale(0.65f);
        m_fields->m_hitboxBtn = CCMenuItemSpriteExtra::create(hitboxSpr, this, menu_selector(MoveUIMenuLayer::onToggleHitboxes));
        m_fields->m_hitboxBtn->setPosition({-76.f, 0.f});
        m_fields->m_hitboxBtn->setVisible(false);

        auto hideSpr = CCSprite::createWithSpriteFrameName("GJ_deleteIcon_001.png");
        hideSpr->setScale(0.75f);
        auto restoreSpr = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
        restoreSpr->setScale(0.75f);
        m_fields->m_visToggleBtn = CCMenuItemToggler::create(hideSpr, restoreSpr, this, menu_selector(MoveUIMenuLayer::onToggleVisibility));
        m_fields->m_visToggleBtn->setPosition({-114.f, 0.f});
        m_fields->m_visToggleBtn->setVisible(false);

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
        editMenu->addChild(m_fields->m_hitboxBtn);
        editMenu->addChild(m_fields->m_visToggleBtn);
        editMenu->setTouchPriority(-600);
        editMenu->setID("move-ui-menu"_spr);
        this->addChild(editMenu, 250);

        m_fields->m_statusLabel = CCLabelBMFont::create("Move UI Acik: Dugme Sec veya Surukle", "goldFont.fnt");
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

    void moveLinkedProfileNodes(CCNode* dragged, CCPoint delta) {
        if (!dragged) return;
        std::string id = std::string(dragged->getID());
        if (id.find("profile") == std::string::npos && id.find("username") == std::string::npos) return;

        for (auto& item : m_fields->m_items) {
            if (!item.node || item.node == dragged) continue;
            std::string otherId = std::string(item.node->getID());
            if (otherId.find("profile") != std::string::npos || otherId.find("username") != std::string::npos) {
                item.node->setPosition(ccpAdd(item.node->getPosition(), delta));
            }
        }
    }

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
                            if (auto btn = typeinfo_cast<CCNode*>(children->objectAtIndex(i))) cached.push_back({btn, btn->getPosition()});
                    }
                    menu->setLayout(nullptr);
                    for (auto& p : cached) p.first->setPosition(p.second);
                }

                if (auto children = menu->getChildren()) {
                    for (unsigned int i = 0; i < children->count(); i++) {
                        if (auto btn = typeinfo_cast<CCNode*>(children->objectAtIndex(i))) {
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

    void repositionSiblings(CCNode* parentMenu) {
        if (!parentMenu) return;
        std::vector<DragItem*> siblings;
        for (auto& item : m_fields->m_items) {
            if (item.node && item.node->getParent() == parentMenu) siblings.push_back(&item);
        }
        if (siblings.size() < 2) return;

        float spanX = std::abs(siblings.back()->origPos.x - siblings.front()->origPos.x);
        float spanY = std::abs(siblings.back()->origPos.y - siblings.front()->origPos.y);
        bool isVertical = spanY >= spanX;

        std::sort(siblings.begin(), siblings.end(), [isVertical](DragItem* a, DragItem* b) {
            return isVertical ? (a->origPos.y > b->origPos.y) : (a->origPos.x < b->origPos.x);
        });

        size_t slotIdx = 0;
        for (auto* sib : siblings) {
            if (sib->node->isVisible() && slotIdx < siblings.size()) {
                sib->node->setPosition(siblings[slotIdx]->origPos);
                slotIdx++;
            }
        }
    }

    void updateHighlights() {
        m_fields->m_highlightDraw->clear();
        if (!m_fields->m_editMode || !m_fields->m_showHitboxes) return;
        for (auto& item : m_fields->m_items) {
            if (!item.node || !item.node->isVisible()) continue;
            bool isSelected = (m_fields->m_overlay->m_selectedItem == &item);
            CCRect r = m_fields->m_overlay->getBounds(item.node);
            CCPoint v[4] = {{r.getMinX(), r.getMinY()}, {r.getMinX(), r.getMaxY()}, {r.getMaxX(), r.getMaxY()}, {r.getMaxX(), r.getMinY()}};
            if (isSelected) {
                m_fields->m_highlightDraw->drawPolygon(v, 4, ccc4f(1.f, 0.9f, 0.f, 0.25f), 2.f, ccc4f(1.f, 0.9f, 0.f, 1.f));
            } else {
                m_fields->m_highlightDraw->drawPolygon(v, 4, ccc4f(0.f, 1.f, 0.f, 0.15f), 1.5f, ccc4f(0.f, 1.f, 0.f, 0.85f));
            }
        }
    }
    void loadUIPositions() {
        auto mod = Mod::get();
        std::set<CCNode*> parentsToReposition;
        for (const auto& item : m_fields->m_items) {
            if (!item.node) continue;
            bool hidden = mod->getSavedValue<bool>(item.key + "-hidden", false);
            item.node->setVisible(!hidden);
            if (hidden) parentsToReposition.insert(item.node->getParent());
            if (mod->hasSavedValue(item.key + "-x") && mod->hasSavedValue(item.key + "-y")) {
                item.node->setPosition({mod->getSavedValue<float>(item.key + "-x"), mod->getSavedValue<float>(item.key + "-y")});
            }
        }
        for (auto* p : parentsToReposition) {
            bool hasCustomPos = false;
            for (const auto& item : m_fields->m_items) {
                if (item.node && item.node->getParent() == p && mod->hasSavedValue(item.key + "-x")) { hasCustomPos = true; break; }
            }
            if (!hasCustomPos) this->repositionSiblings(p);
        }
    }

    void saveUIPositions() {
        auto mod = Mod::get();
        for (const auto& item : m_fields->m_items) {
            if (item.node) {
                mod->setSavedValue(item.key + "-x", item.node->getPositionX());
                mod->setSavedValue(item.key + "-y", item.node->getPositionY());
                mod->setSavedValue(item.key + "-hidden", !item.node->isVisible());
            }
        }
    }

    void onToggleVisibility(CCObject* sender) {
        auto toggler = static_cast<CCMenuItemToggler*>(sender);
        bool willRestore = toggler->isToggled();
        if (!willRestore) {
            auto sel = m_fields->m_overlay->m_selectedItem;
            if (!sel || !sel->node) {
                Notification::create("Once gizlenecek dugmeye dokun!", NotificationIcon::Warning)->show();
                toggler->toggle(true);
                return;
            }
            sel->node->setVisible(false);
            m_fields->m_hiddenStack.push_back(sel->key);
            this->repositionSiblings(sel->node->getParent());
            this->saveUIPositions();
            this->updateHighlights();
            Notification::create("Dugme gizlendi ve hizalandi!", NotificationIcon::Info)->show();
        } else {
            if (m_fields->m_hiddenStack.empty()) {
                Notification::create("Geri getirilecek gizli dugme yok!", NotificationIcon::Warning)->show();
                toggler->toggle(false);
                return;
            }
            std::string lastKey = m_fields->m_hiddenStack.back();
            m_fields->m_hiddenStack.pop_back();
            for (auto& item : m_fields->m_items) {
                if (item.key == lastKey && item.node) {
                    item.node->setVisible(true);
                    this->repositionSiblings(item.node->getParent());
                    m_fields->m_overlay->m_selectedItem = &item;
                    break;
                }
            }
            this->saveUIPositions();
            this->updateHighlights();
            Notification::create("Dugme geri getirildi!", NotificationIcon::Success)->show();
        }
    }

    void onToggleHitboxes(CCObject*) {
        m_fields->m_showHitboxes = !m_fields->m_showHitboxes;
        if (m_fields->m_hitboxBtn) m_fields->m_hitboxBtn->setOpacity(m_fields->m_showHitboxes ? 255 : 110);
        this->updateHighlights();
    }

    void onResetUI(CCObject*) {
        auto mod = Mod::get();
        m_fields->m_hiddenStack.clear();
        m_fields->m_overlay->m_selectedItem = nullptr;
        if (m_fields->m_visToggleBtn) m_fields->m_visToggleBtn->toggle(false);
        for (const auto& item : m_fields->m_items) {
            if (item.node) {
                item.node->setVisible(true);
                item.node->setPosition(item.origPos);
                mod->setSavedValue(item.key + "-x", item.origPos.x);
                mod->setSavedValue(item.key + "-y", item.origPos.y);
                mod->setSavedValue(item.key + "-hidden", false);
            }
        }
        this->updateHighlights();
        Notification::create("Move UI: Ana Menu Sifirlandi!", NotificationIcon::Success)->show();
    }

    void onToggleEditMode(CCObject*) {
        m_fields->m_editMode = !m_fields->m_editMode;
        if (m_fields->m_editMode) this->collectEditableItems();
        m_fields->m_overlay->m_active = m_fields->m_editMode;
        m_fields->m_statusLabel->setVisible(m_fields->m_editMode);
        m_fields->m_resetBtn->setVisible(m_fields->m_editMode);
        m_fields->m_hitboxBtn->setVisible(m_fields->m_editMode);
        m_fields->m_visToggleBtn->setVisible(m_fields->m_editMode);
        this->updateHighlights();
        if (!m_fields->m_editMode) {
            this->saveUIPositions();
            Notification::create("Move UI: Menu Kaydedildi!", NotificationIcon::Success)->show();
        } else {
            Notification::create("Move UI: Dugme sec veya surukle!", NotificationIcon::Info)->show();
        }
    }
};
