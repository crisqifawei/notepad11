#pragma once

#include <QDialog>
#include <QMetaType>

class QLineEdit;
class QCheckBox;

struct SearchOptions
{
    bool regex = false;
    bool caseSensitive = false;
    bool wholeWord = false;
    bool wrap = true;
};
Q_DECLARE_METATYPE(SearchOptions)

class FindReplaceDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FindReplaceDialog(QWidget *parent = nullptr);

    QString findText() const;
    QString replaceText() const;
    SearchOptions options() const;
    void setFindText(const QString &text);
    void setFindOnly(bool findOnly);

signals:
    void findRequested(const QString &text, const SearchOptions &opts);
    void findAllRequested(const QString &text, const SearchOptions &opts);
    void replaceRequested(const QString &text, const QString &replacement, const SearchOptions &opts);
    void replaceAllRequested(const QString &text, const QString &replacement, const SearchOptions &opts);

private:
    QLineEdit *findEdit_ = nullptr;
    QLineEdit *replaceEdit_ = nullptr;
    QCheckBox *regexCheck_ = nullptr;
    QCheckBox *caseCheck_ = nullptr;
    QCheckBox *wordCheck_ = nullptr;
    QCheckBox *wrapCheck_ = nullptr;
};
