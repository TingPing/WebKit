/*
 * Copyright (C) 2026 Igalia S.L. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "config.h"
#include "VirtualKeyboard.h"

#include "ContextDestructionObserverInlines.h"
#include "DOMRect.h"
#include "Document.h"
#include "DocumentPage.h"
#include "Event.h"
#include "EventNames.h"
#include "EventTargetInlines.h"
#include "FrameDestructionObserverInlines.h"
#include "LocalFrame.h"
#include "Navigator.h"
#include "Page.h"
#include "ViewportArguments.h"
#include <JavaScriptCore/ConsoleTypes.h>
#include <wtf/TZoneMallocInlines.h>

namespace WebCore {

WTF_MAKE_TZONE_ALLOCATED_IMPL(VirtualKeyboard);

Ref<VirtualKeyboard> VirtualKeyboard::create(Navigator& navigator)
{
    Ref virtualKeyboard = adoptRef(*new VirtualKeyboard(navigator));
    virtualKeyboard->suspendIfNeeded();
    return virtualKeyboard;
}

VirtualKeyboard::VirtualKeyboard(Navigator& navigator)
    : ActiveDOMObject(protect(navigator.scriptExecutionContext()))
    , m_navigator(navigator)
    , m_lastBoundingRect(currentBoundingRect())
    , m_boundingRect(DOMRect::create(m_lastBoundingRect))
{
}

VirtualKeyboard::~VirtualKeyboard() = default;

bool VirtualKeyboard::virtualHasPendingActivity() const
{
    return hasEventListeners();
}

Navigator* VirtualKeyboard::navigator()
{
    return m_navigator.get();
}

ScriptExecutionContext* VirtualKeyboard::scriptExecutionContext() const
{
    return ActiveDOMObject::scriptExecutionContext();
}

RefPtr<Document> VirtualKeyboard::document() const
{
    RefPtr navigator = m_navigator.get();
    return navigator ? navigator->document() : nullptr;
}

static RefPtr<VirtualKeyboard> virtualKeyboardIfExists(const Document& document)
{
    RefPtr window = document.window();
    RefPtr navigator = window ? window->optionalNavigator() : nullptr;
    return navigator ? NavigatorVirtualKeyboard::virtualKeyboardIfExists(*navigator) : nullptr;
}

// Like in Chromium, the keyboard geometry is only exposed while the keyboard overlays the content, either because the
// page set navigator.virtualKeyboard.overlaysContent or because of interactive-widget=overlays-content. Otherwise the
// UA already resizes the viewport to keep content out from under the keyboard.
static bool virtualKeyboardOverlaysContent(const Document& topDocument)
{
    if (topDocument.viewportArguments().interactiveWidgetValue == InteractiveWidgetValue::OverlaysContent)
        return true;

    RefPtr virtualKeyboard = virtualKeyboardIfExists(topDocument);
    return virtualKeyboard && virtualKeyboard->overlaysContent();
}

FloatRect VirtualKeyboard::currentBoundingRect() const
{
    RefPtr document = this->document();
    return document ? boundingRectForDocument(*document) : FloatRect { };
}

FloatRect VirtualKeyboard::boundingRectForDocument(const Document& document)
{
    RefPtr frame = document.frame();
    // Only the top-level document is informed of the virtual keyboard geometry.
    if (!frame || !frame->isMainFrame())
        return { };

    RefPtr page = frame->page();
    if (!page || !virtualKeyboardOverlaysContent(document))
        return { };

    // The page reports the geometry in view coordinates. Like other UA-provided viewport
    // geometry (e.g. safe area insets), this ignores pinch zoom, but it must account for page zoom.
    auto rect = page->virtualKeyboardBoundingRect();
    if (float zoom = frame->pageZoomFactor(); zoom > 0 && zoom != 1)
        rect.scale(1 / zoom);
    return rect;
}

// https://w3c.github.io/virtual-keyboard/#dom-virtualkeyboard-ongeometrychange
void VirtualKeyboard::boundingRectChanged()
{
    // Most changes are not exposed, for instance while the keyboard does not overlay content.
    if (currentBoundingRect() == m_lastBoundingRect)
        return;

    queueTaskKeepingObjectAlive(*this, TaskSource::UserInteraction, [](auto& virtualKeyboard) {
        auto rect = virtualKeyboard.currentBoundingRect();
        if (virtualKeyboard.m_lastBoundingRect == rect)
            return;

        // Replace the rect rather than mutating it, so that rects handed out earlier are not affected.
        virtualKeyboard.m_lastBoundingRect = rect;
        virtualKeyboard.m_boundingRect = DOMRect::create(rect);
        virtualKeyboard.dispatchEvent(Event::create(eventNames().geometrychangeEvent, Event::CanBubble::No, Event::IsCancelable::No));
    });
}

// https://w3c.github.io/virtual-keyboard/#dom-virtualkeyboard-boundingrect
Ref<DOMRect> VirtualKeyboard::boundingRect() const
{
    return m_boundingRect;
}

// https://w3c.github.io/virtual-keyboard/#dom-virtualkeyboard-overlayscontent
void VirtualKeyboard::setOverlaysContent(bool overlaysContent)
{
    RefPtr document = this->document();
    RefPtr frame = document ? document->frame() : nullptr;
    if (!frame)
        return;

    // https://w3c.github.io/virtual-keyboard/#security-and-privacy: overlaysContent may only be set in a top-level browsing context.
    if (!frame->isMainFrame()) {
        document->addConsoleMessage(MessageSource::JS, MessageLevel::Warning, "Setting navigator.virtualKeyboard.overlaysContent is only supported in the top-level browsing context."_s);
        return;
    }

    if (m_overlaysContent == overlaysContent)
        return;

    m_overlaysContent = overlaysContent;

    RefPtr page = frame->page();
    if (!page)
        return;

    // When the keyboard overlays content, the viewports are not resized; the UI process learns about it with the next rendering update.
    page->scheduleRenderingUpdate({ });

    // The keyboard geometry is only exposed while the keyboard overlays content.
    page->virtualKeyboardGeometryInMainDocumentMayHaveChanged();
}

} // namespace WebCore
