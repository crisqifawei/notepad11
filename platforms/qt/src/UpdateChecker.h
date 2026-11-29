#pragma once

#include <QObject>

class QNetworkAccessManager;

class UpdateChecker : public QObject
{
    Q_OBJECT

public:
    explicit UpdateChecker(QObject *parent = nullptr);

    void checkForUpdates();

signals:
    void updateAvailable(const QString &version, const QString &url, const QString &notes);
    void upToDate();
    void error(const QString &message);

private:
    QNetworkAccessManager *nam_;
};
