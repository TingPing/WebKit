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
#include "EventTargetInlines.h"
#include "Navigator.h"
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
    , m_boundingRect(DOMRect::create())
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

// https://w3c.github.io/virtual-keyboard/#dom-virtualkeyboard-boundingrect
Ref<DOMRect> VirtualKeyboard::boundingRect() const
{
    return m_boundingRect;
}

// https://w3c.github.io/virtual-keyboard/#dom-virtualkeyboard-overlayscontent
void VirtualKeyboard::setOverlaysContent(bool overlaysContent)
{
    // FIXME: Only allow this in a top-level browsing context, and stop resizing the viewports when set.
    m_overlaysContent = overlaysContent;
}

} // namespace WebCore
