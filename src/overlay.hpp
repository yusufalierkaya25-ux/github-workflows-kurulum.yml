#pragma once
#include <Geode/Geode.hpp>

using namespace geode::prelude;

struct DragItem {
    std::string key;
    CCNode* node;
    CCPoint origPos;
};

class UITouchOverlay : public CCLayer {
public:
    bool m_active = false;
    bool m_groupMode = false;
    std::vector<DragItem>* m_items = nullptr;
    CCNode* m_draggedNode = nullptr;
    DragItem* m_selectedItem = nullptr;
    CCPoint m_touchOffset = {0, 0};
    std::function<void()> m_onUpdate;
    std::function<void(DragItem*)> m_onSelect;
    std::function<void(CCNode*, CCPoint)> m_onDragDelta;

    static UITouchOverlay* create(
        std::vector<DragItem>* items,
        bool groupMode,
        std::function<void()> onUpdate,
        std::function<void(DragItem*)> onSelect = nullptr,
        std::function<void(CCNode*, CCPoint)> onDragDelta = nullptr
    ) {
        auto ret = new UITouchOverlay();
        if (ret && ret->init()) {
            ret->m_items = items;
            ret->m_groupMode = groupMode;
            ret->m_onUpdate = onUpdate;
            ret->m_onSelect = onSelect;
            ret->m_onDragDelta = onDragDelta;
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
        if (!m_groupMode) {
            CCPoint wp = node->getParent()->convertToWorldSpace(node->getPosition());
            CCSize s = node->getScaledContentSize();
            float w = std::max(s.width, 36.f), h = std::max(s.height, 36.f);
            return CCRectMake(wp.x - w / 2.f - 6.f, wp.y - h / 2.f - 6.f, w + 12.f, h + 12.f);
        }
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
                m_selectedItem = &item;
                m_touchOffset = ccpSub(item.node->getPosition(), item.node->getParent()->convertToNodeSpace(tp));
                if (m_onSelect) m_onSelect(m_selectedItem);
                if (m_onUpdate) m_onUpdate();
                return true;
            }
        }
        return false;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (m_active && m_draggedNode) {
            CCPoint oldPos = m_draggedNode->getPosition();
            CCPoint newPos = ccpAdd(m_draggedNode->getParent()->convertToNodeSpace(touch->getLocation()), m_touchOffset);
            m_draggedNode->setPosition(newPos);
            if (m_onDragDelta) m_onDragDelta(m_draggedNode, ccpSub(newPos, oldPos));
            if (m_onUpdate) m_onUpdate();
        }
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override { m_draggedNode = nullptr; }
    void ccTouchCancelled(CCTouch*, CCEvent*) override { m_draggedNode = nullptr; }
};
