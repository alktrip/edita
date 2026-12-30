// This file is part of Edita.
// Copyright (C) 2026 Edita contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QUtiMimeConverter>

namespace edita {

// El RTF del portapapeles de macOS (public.rtf) como text/rtf, y al revés. Qt solo lo usa para
// su texto con formato: sin esto, «Pegar contenido RTF» no ve el de otros programas ni ellos el
// que copian los plugins (NppExport). Vale mientras exista: uno por aplicación.
class RtfPasteboard final : public QUtiMimeConverter
{
public:
    QString mimeForUti(const QString& uti) const override;
    QString utiForMime(const QString& mime) const override;
    QVariant convertToMime(const QString& mime, const QList<QByteArray>& data, const QString& uti) const override;
    QList<QByteArray> convertFromMime(const QString& mime, const QVariant& data, const QString& uti) const override;
};

} // namespace edita
