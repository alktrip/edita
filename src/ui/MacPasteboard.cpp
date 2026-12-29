// This file is part of Edita.
// Copyright (C) 2026 Edita contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/MacPasteboard.h"

#include <QVariant>

namespace edita {

namespace {
const QString kUti = QStringLiteral("public.rtf");
const QString kMime = QStringLiteral("text/rtf");
} // namespace

QString RtfPasteboard::mimeForUti(const QString& uti) const
{
    return uti == kUti ? kMime : QString();
}

QString RtfPasteboard::utiForMime(const QString& mime) const
{
    return mime == kMime ? kUti : QString();
}

QVariant RtfPasteboard::convertToMime(const QString& mime, const QList<QByteArray>& data, const QString& uti) const
{
    return canConvert(mime, uti) && !data.isEmpty() ? QVariant(data.first()) : QVariant();
}

QList<QByteArray> RtfPasteboard::convertFromMime(const QString& mime, const QVariant& data, const QString& uti) const
{
    return canConvert(mime, uti) ? QList<QByteArray>{data.toByteArray()} : QList<QByteArray>();
}

} // namespace edita
