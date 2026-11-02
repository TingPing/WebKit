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

#pragma once

#include "ActiveDOMObject.h"
#include "EventTarget.h"
#include "EventTargetInterfaces.h"
#include "FloatRect.h"
#include <wtf/RefCounted.h>
#include <wtf/WeakPtr.h>

namespace WebCore {

class DOMRect;
class Document;
class Navigator;

class VirtualKeyboard final : public RefCounted<VirtualKeyboard>, public ActiveDOMObject, public EventTarget {
    WTF_MAKE_TZONE_ALLOCATED(VirtualKeyboard);
public:
    void ref() const final { RefCounted::ref(); }
    void deref() const final { RefCounted::deref(); }

    static Ref<VirtualKeyboard> create(Navigator&);
    ~VirtualKeyboard();

    Navigator* LEGACY_NODELETE navigator();

    Ref<DOMRect> boundingRect() const;

    bool overlaysContent() const { return m_overlaysContent; }
    void setOverlaysContent(bool);

    // Called when the page's virtual keyboard geometry changes.
    void boundingRectChanged();

    // The intersection of the virtual keyboard and the document's viewport, in client coordinates.
    static FloatRect boundingRectForDocument(const Document&);

private:
    explicit VirtualKeyboard(Navigator&);

    FloatRect currentBoundingRect() const;
    RefPtr<Document> document() const;

    // ActiveDOMObject
    bool virtualHasPendingActivity() const final;

    // EventTarget
    ScriptExecutionContext* scriptExecutionContext() const final;
    enum EventTargetInterfaceType eventTargetInterface() const final { return EventTargetInterfaceType::VirtualKeyboard; }
    void refEventTarget() final { ref(); }
    void derefEventTarget() final { deref(); }

    WeakPtr<Navigator> m_navigator;
    // The DOMRect handed out to script is mutable, so change detection uses a separate copy of the last rect.
    FloatRect m_lastBoundingRect;
    Ref<DOMRect> m_boundingRect;
    bool m_overlaysContent { false };
};

} // namespace WebCore

SPECIALIZE_TYPE_TRAITS_EVENTTARGET(VirtualKeyboard)
