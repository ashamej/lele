#include "ui/theme/wallpaper.h"
#include "discoverpage.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "core/playback/playbackcontroller.h"
#include "ui/theme/thememanager.h"
#include "ui/widgets/icons.h"

namespace {
class ClashBanner : public QWidget
{
public:
    explicit ClashBanner(QWidget *parent = nullptr) : QWidget(parent) { setMinimumHeight(186); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        const ThemeColors &c = ThemeManager::instance().palette();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        p.setBrush(c.primary);
        p.drawRoundedRect(rect(), 24.0, 24.0);

        p.save();
        p.setClipRect(rect());
        p.setBrush(c.clash);
        p.drawEllipse(QPointF(width() - 56, height() - 16), 92, 92);
        p.translate(width() - 178, 34);
        p.rotate(14);
        p.setBrush(c.highlight);
        p.drawRoundedRect(QRectF(0, 0, 44, 44), 12, 12);
        p.restore();
    }
};
} // namespace

DiscoverPage::DiscoverPage(PlaybackController *controller, QWidget *parent)
    : QWidget(parent)
    , m_controller(controller)
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *body = new QWidget();
    auto *lay = new QVBoxLayout(body);
    lay->setContentsMargins(24, 22, 24, 10);
    lay->setSpacing(20);

    m_banner = new ClashBanner(body);
    lay->addWidget(m_banner);

    m_provGrid = new QWidget(body);
    lay->addWidget(m_provGrid);

    m_hotGrid = new QWidget(body);
    lay->addWidget(m_hotGrid);
    lay->addStretch();

    scroll->setWidget(body);
    outer->addWidget(scroll);

    connect(m_controller, &PlaybackController::loginStateChanged, this, &DiscoverPage::applyTheme);
    applyTheme();
}

void DiscoverPage::applyTheme()
{
    const ThemeColors &c = ThemeManager::instance().palette();
    const QString bStr = QStringLiteral("rgba(%1,%2,%3,%4)")
                             .arg(c.border.red()).arg(c.border.green())
                             .arg(c.border.blue()).arg(c.border.alpha());

    // 重建 Banner 内容
    if (m_banner->layout()) {
        QLayoutItem *it;
        while ((it = m_banner->layout()->takeAt(0)) != nullptr) {
            if (it->widget()) it->widget()->deleteLater();
            delete it;
        }
        delete m_banner->layout();
    }
    auto *bl = new QVBoxLayout(m_banner);
    bl->setContentsMargins(30, 26, 30, 26);
    bl->setSpacing(10);
    auto *title = new QLabel(QStringLiteral("在线发现"), m_banner);
    title->setStyleSheet(QStringLiteral("font-size: 30px; font-weight: 800; color: %1;").arg(c.onPrimary.name()));
    auto *desc = new QLabel(QStringLiteral("直连 D:\\IT\\music 原生 Qt 音源后端，一键联动右侧滑块抽屉搜索网易云、酷我与 QQ 音乐。"), m_banner);
    desc->setWordWrap(true);
    desc->setStyleSheet(QStringLiteral("font-size: 13px; color: %1;").arg(c.onPrimary.name()));
    auto *openBtn = new QPushButton(QStringLiteral("  打开右侧在线搜索抽屉"), m_banner);
    openBtn->setCursor(Qt::PointingHandCursor);
    openBtn->setFixedHeight(40);
    openBtn->setIcon(Icons::icon(AppIcon::Search, c.clash, 16));
    openBtn->setStyleSheet(
        QStringLiteral("QPushButton { background: %1; color: %2; border: none; border-radius: 14px; "
                       "padding: 0 20px; font-size: 13px; font-weight: 700; }")
            .arg(c.surface.name(), c.ink.name()));
    connect(openBtn, &QPushButton::clicked, this, [this]() {
        emit openSearchDrawerOnline(QString(), QString());
    });
    auto *bw = new QHBoxLayout();
    bw->addWidget(openBtn);
    bw->addStretch();
    bl->addWidget(title);
    bl->addWidget(desc);
    bl->addSpacing(6);
    bl->addLayout(bw);

    // 三平台状态卡片
    if (m_provGrid->layout()) {
        QLayoutItem *it;
        while ((it = m_provGrid->layout()->takeAt(0)) != nullptr) {
            if (it->widget()) it->widget()->deleteLater();
            delete it;
        }
        delete m_provGrid->layout();
    }
    auto *pg = new QGridLayout(m_provGrid);
    pg->setContentsMargins(0, 0, 0, 0);
    pg->setSpacing(14);
    const QList<QStringList> provs{
        {QStringLiteral("netease"), QStringLiteral("网易云音乐"), QStringLiteral("公开试听与歌词可用，登录后解锁会员接口")},
        {QStringLiteral("kuwo"), QStringLiteral("酷我音乐"), QStringLiteral("公开接口免登录直连搜索与完整试听")},
        {QStringLiteral("qq"), QStringLiteral("QQ 音乐"), QStringLiteral("搜索免登录，播放地址与多数歌词需登录凭证")},
    };
    for (int i = 0; i < provs.size(); ++i) {
        const QString key = provs[i][0];
        const bool ok = m_controller->isPlatformLoggedIn(key);
        auto *card = new QWidget(m_provGrid);
        card->setStyleSheet(
            QStringLiteral("background: %1; border: 1px solid %2; border-radius: 20px;").arg(Wallpaper::tint(), bStr));
        auto *cl = new QVBoxLayout(card);
        cl->setContentsMargins(18, 16, 18, 16);
        cl->setSpacing(10);
        auto *top = new QHBoxLayout();
        auto *nm = new QLabel(provs[i][1], card);
        nm->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: 700; color: %1; border: none;").arg(c.ink.name()));
        auto *st = new QLabel(ok ? QStringLiteral("已就绪") : QStringLiteral("待登录"), card);
        st->setStyleSheet(
            QStringLiteral("background: %1; color: %2; border-radius: 10px; padding: 3px 9px; font-size: 11px; font-weight: 700; border: none;")
                .arg(ok ? QStringLiteral("rgba(%1,%2,%3,%4)").arg(c.primarySoft.red()).arg(c.primarySoft.green()).arg(c.primarySoft.blue()).arg(c.primarySoft.alpha()) : c.surfaceAlt.name(),
                     ok ? c.primary.name() : c.muted.name()));
        top->addWidget(nm);
        top->addStretch();
        top->addWidget(st);
        cl->addLayout(top);

        auto *note = new QLabel(provs[i][2], card);
        note->setWordWrap(true);
        note->setStyleSheet(QStringLiteral("font-size: 12px; color: %1; border: none;").arg(c.muted.name()));
        cl->addWidget(note);

        auto *ar = new QHBoxLayout();
        auto *tryBtn = new QPushButton(QStringLiteral("搜一首试试"), card);
        tryBtn->setObjectName(QStringLiteral("softPrimaryBtn"));
        tryBtn->setCursor(Qt::PointingHandCursor);
        connect(tryBtn, &QPushButton::clicked, this, [this, key]() {
            emit openSearchDrawerOnline(QStringLiteral("晴天"), key);
        });
        auto *loginBtn = new QPushButton(card);
        loginBtn->setObjectName(QStringLiteral("secondaryBtn"));
        loginBtn->setFixedSize(36, 36);
        loginBtn->setIcon(Icons::icon(AppIcon::Key, c.muted, 15));
        connect(loginBtn, &QPushButton::clicked, this, [this, key]() {
            m_controller->loginOrManagePlatform(key, window());
        });
        ar->addWidget(tryBtn, 1);
        ar->addWidget(loginBtn);
        cl->addLayout(ar);
        pg->addWidget(card, 0, i);
    }

    // 快捷搜索灵感
    if (m_hotGrid->layout()) {
        QLayoutItem *it;
        while ((it = m_hotGrid->layout()->takeAt(0)) != nullptr) {
            if (it->widget()) it->widget()->deleteLater();
            delete it;
        }
        delete m_hotGrid->layout();
    }
    auto *hg = new QGridLayout(m_hotGrid);
    hg->setContentsMargins(0, 0, 0, 0);
    hg->setSpacing(12);
    const QList<QStringList> hots{
        {QStringLiteral("复古都市"), QStringLiteral("City Pop 夜行"), QStringLiteral("Plastic Love")},
        {QStringLiteral("经典华语"), QStringLiteral("华语晴天旋律"), QStringLiteral("周杰伦 晴天")},
        {QStringLiteral("人气热门"), QStringLiteral("日系氛围电音"), QStringLiteral("YOASOBI")},
        {QStringLiteral("纯音精选"), QStringLiteral("轻音乐专注"), QStringLiteral("坂本龙一")},
        {QStringLiteral("午后松弛"), QStringLiteral("独立民谣风"), QStringLiteral("陈粒")},
        {QStringLiteral("温暖声线"), QStringLiteral("治愈女声"), QStringLiteral("孙燕姿")},
    };
    for (int i = 0; i < hots.size(); ++i) {
        auto *btn = new QPushButton(m_hotGrid);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFixedHeight(86);
        btn->setStyleSheet(
            QStringLiteral("QPushButton { background: %1; border: 1px solid %2; border-radius: 18px; text-align: left; } "
                           "QPushButton:hover { border-color: %3; }")
                .arg(Wallpaper::tint(), bStr, c.clash.name()));
        auto *hl = new QVBoxLayout(btn);
        hl->setContentsMargins(16, 12, 16, 12);
        hl->setSpacing(4);
        auto *tag = new QLabel(hots[i][0], btn);
        tag->setAttribute(Qt::WA_TransparentForMouseEvents);
        tag->setStyleSheet(QStringLiteral("color: %1; font-size: 11px; font-weight: 700; border: none; background: transparent;")
                               .arg(i % 2 == 0 ? c.primary.name() : c.clash.name()));
        auto *lbl = new QLabel(hots[i][1], btn);
        lbl->setAttribute(Qt::WA_TransparentForMouseEvents);
        lbl->setStyleSheet(QStringLiteral("color: %1; font-size: 15px; font-weight: 700; border: none; background: transparent;")
                               .arg(c.ink.name()));
        auto *kw = new QLabel(QStringLiteral("关键词：%1").arg(hots[i][2]), btn);
        kw->setAttribute(Qt::WA_TransparentForMouseEvents);
        kw->setStyleSheet(QStringLiteral("color: %1; font-size: 11px; border: none; background: transparent;")
                              .arg(c.muted.name()));
        hl->addWidget(tag);
        hl->addWidget(lbl);
        hl->addWidget(kw);
        connect(btn, &QPushButton::clicked, this, [this, q = hots[i][2]]() {
            emit openSearchDrawerOnline(q, QString());
        });
        hg->addWidget(btn, i / 3, i % 3);
    }

    m_banner->update();
}
