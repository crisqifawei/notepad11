#include "UpdateChecker.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QVersionNumber>

namespace {

// 当前版本，由 CMake 以 -DAPP_VERSION 注入（与 project(VERSION) 一致）。
#ifndef APP_VERSION
#define APP_VERSION "7.26.0"
#endif

const QUrl kLatestUrl(QStringLiteral("https://9soc.cn/notepad-latest.json"));

} // namespace

UpdateChecker::UpdateChecker(QObject *parent)
    : QObject(parent)
    , nam_(new QNetworkAccessManager(this))
{
}

void UpdateChecker::checkForUpdates()
{
    QNetworkRequest request(kLatestUrl);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("Notepad11/") + QStringLiteral(APP_VERSION));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

    QNetworkReply *reply = nam_->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit error(reply->errorString());
            return;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (!doc.isObject()) {
            emit error(QStringLiteral("invalid version info"));
            return;
        }

        const QJsonObject obj = doc.object();
        const QVersionNumber latest = QVersionNumber::fromString(obj.value(QStringLiteral("version")).toString());
        const QVersionNumber current = QVersionNumber::fromString(QStringLiteral(APP_VERSION));

        if (latest.isNull() || current.isNull() || latest <= current) {
            emit upToDate();
            return;
        }

        emit updateAvailable(obj.value(QStringLiteral("version")).toString(),
                             obj.value(QStringLiteral("url")).toString(),
                             obj.value(QStringLiteral("notes")).toString());
    });
}
