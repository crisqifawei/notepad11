#include "FindReplaceDialog.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

FindReplaceDialog::FindReplaceDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Find and Replace"));

    findEdit_ = new QLineEdit(this);
    replaceEdit_ = new QLineEdit(this);

    regexCheck_ = new QCheckBox(tr("Regular expression"), this);
    caseCheck_ = new QCheckBox(tr("Match case"), this);
    wordCheck_ = new QCheckBox(tr("Whole words only"), this);
    wrapCheck_ = new QCheckBox(tr("Wrap around"), this);
    wrapCheck_->setChecked(true);

    auto *form = new QFormLayout;
    form->addRow(tr("Find what:"), findEdit_);
    form->addRow(tr("Replace with:"), replaceEdit_);

    auto *optionsLayout = new QHBoxLayout;
    optionsLayout->addWidget(regexCheck_);
    optionsLayout->addWidget(caseCheck_);
    optionsLayout->addWidget(wordCheck_);
    optionsLayout->addWidget(wrapCheck_);

    auto *findBtn = new QPushButton(tr("&Find Next"), this);
    auto *findAllBtn = new QPushButton(tr("Find &All"), this);
    auto *replaceBtn = new QPushButton(tr("&Replace"), this);
    auto *replaceAllBtn = new QPushButton(tr("Replace &All"), this);
    auto *closeBtn = new QPushButton(tr("&Close"), this);

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(findBtn);
    buttons->addWidget(findAllBtn);
    buttons->addWidget(replaceBtn);
    buttons->addWidget(replaceAllBtn);
    buttons->addStretch();
    buttons->addWidget(closeBtn);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addLayout(optionsLayout);
    layout->addLayout(buttons);

    connect(findBtn, &QPushButton::clicked, this, [this] {
        emit findRequested(findEdit_->text(), options());
    });
    connect(findAllBtn, &QPushButton::clicked, this, [this] {
        emit findAllRequested(findEdit_->text(), options());
    });
    connect(replaceBtn, &QPushButton::clicked, this, [this] {
        emit replaceRequested(findEdit_->text(), replaceEdit_->text(), options());
    });
    connect(replaceAllBtn, &QPushButton::clicked, this, [this] {
        emit replaceAllRequested(findEdit_->text(), replaceEdit_->text(), options());
    });
    connect(closeBtn, &QPushButton::clicked, this, &QWidget::hide);
}

QString FindReplaceDialog::findText() const
{
    return findEdit_->text();
}

QString FindReplaceDialog::replaceText() const
{
    return replaceEdit_->text();
}

SearchOptions FindReplaceDialog::options() const
{
    SearchOptions opts;
    opts.regex = regexCheck_->isChecked();
    opts.caseSensitive = caseCheck_->isChecked();
    opts.wholeWord = wordCheck_->isChecked();
    opts.wrap = wrapCheck_->isChecked();
    return opts;
}

void FindReplaceDialog::setFindText(const QString &text)
{
    findEdit_->setText(text);
}

void FindReplaceDialog::setFindOnly(bool findOnly)
{
    replaceEdit_->setEnabled(!findOnly);
}
