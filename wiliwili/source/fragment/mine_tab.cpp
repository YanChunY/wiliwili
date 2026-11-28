//
// Created by fang on 2022/6/9.
//

#include <algorithm>
#include <borealis/core/thread.hpp>
#include <borealis/core/touch/tap_gesture.hpp>
#include <borealis/views/cells/cell_detail.hpp>
#include <borealis/views/dialog.hpp>
#include <borealis/views/label.hpp>
#include <borealis/views/scrolling_frame.hpp>

#include "fragment/mine_tab.hpp"
#include "fragment/mine_qr_login.hpp"
#include "utils/image_helper.hpp"
#include "utils/config_helper.hpp"
#include "utils/number_helper.hpp"

#include "fragment/mine_collection.hpp"
#include "fragment/mine_history.hpp"
#include "fragment/mine_bangumi.hpp"
#include "fragment/dynamic_tab.hpp"
#include "fragment/mine_later.hpp"

#include "bilibili.h"
#include "bilibili/result/mine_result.h"
#include "bilibili/util/http.hpp"
#include "utils/shortcut_helper.hpp"

using namespace brls;
using namespace brls::literals;

MineTab::MineTab() {
    this->inflateFromXMLRes("xml/fragment/mine_tab.xml");
    brls::Logger::debug("Fragment MineTab: create");

    this->loginCb.subscribe([this](bilibili::LoginInfo status) {
        if (status == bilibili::LoginInfo::SUCCESS) {
            brls::Logger::debug("{}", "wiliwili/mine/login/success"_i18n);
            this->requestData();
            try {
                this->mineHistory->requestData(true);
            } catch (...) {
            }
            try {
                this->mineCollection->requestData(true);
            } catch (...) {
            }
            try {
                this->mineSubscription->requestData(true);
            } catch (...) {
            }
            try {
                this->mineAnime->requestData(true);
            } catch (...) {
            }
            try {
                this->mineSeries->requestData(true);
            } catch (...) {
            }
            try {
                this->mineLater->requestData();
            } catch (...) {
            }
            try {
                //动态页刷新
                auto mainTab = dynamic_cast<AutoTabFrame*>(this->getParent());
                auto* tab    = (DynamicTab*)mainTab->getTab(1)->getAttachedView();
                if (!tab) {
                    brls::sync([mainTab]() {
                        auto tab = dynamic_cast<DynamicTab*>(mainTab->getTab(1)->createAttachedView());
                        tab->requestUpList();
                        tab->requestDynamicVideoList(1, "");
                    });
                } else {
                    tab->requestUpList();
                    tab->requestDynamicVideoList(1, "");
                }
            } catch (...) {
                brls::Logger::error("error: cannot refresh activity page");
            }
        }
    });

    // 初始化用户区域内容
    this->onUserNotLogin();
    // 在用户登录的情况获取到之前先清空点击事件
    boxGotoUserSpace->registerClickAction([](...) -> bool { return true; });
    this->requestData();

    GA("user", {{"id", ProgramConfig::instance().getUserID()}})
    GA("user", {{"user_id", ProgramConfig::instance().getUserID()}})
}

void MineTab::onCreate() {
    this->registerTabAction("wiliwili/mine/login/refresh"_i18n, brls::ControllerButton::BUTTON_X,
                            ShortcutHelper::getRefresh(),
                            [this](brls::View* view) -> bool {
                                this->requestData();
                                return true;
                            });
    this->boxGotoUserSpace->addGestureRecognizer(new TapGestureRecognizer(this->boxGotoUserSpace));

    this->registerTabAction(
        "上一项", brls::ControllerButton::BUTTON_LB,
        ShortcutHelper::getLast(),
        [this](brls::View* view) -> bool {
            tabFrame->focus2LastTab();
            return true;
        },
        true);

    this->registerTabAction(
        "下一项", brls::ControllerButton::BUTTON_RB,
        ShortcutHelper::getNext(),
        [this](brls::View* view) -> bool {
            tabFrame->focus2NextTab();
            return true;
        },
        true);
}

MineTab::~MineTab() { brls::Logger::debug("Fragment MineTabActivity: delete"); }

void MineTab::onUserNotLogin() {
    boxGotoUserSpace->registerAction(
        "hints/ok"_i18n, BUTTON_A,
        [this](View*) -> bool {
            auto dialog = new brls::Dialog(MineQrLogin::create(this->loginCb));
            dialog->addButton("hints/cancel"_i18n, []() {
            });
            dialog->open();
            return true;
        },
        false, false, SOUND_CLICK);

    ASYNC_RETAIN
    brls::sync([ASYNC_TOKEN]() {
        ASYNC_RELEASE
        labelUserName->setText("wiliwili/mine/login/click"_i18n);
        imageUserAvater->setImageFromRes("pictures/default_avatar.png");
        labelSign->setText("");
        labelCoins->setText("0");
        labelFollower->setText("0");
        labelFollowing->setText("0");
    });
}

void MineTab::showAccountDialog() {
    auto& config        = ProgramConfig::instance();
    auto accounts       = config.getAccounts();
    std::string current = config.getUserID();

    float width   = std::min(800.0f, brls::Application::contentWidth - 40);
    auto* content = new brls::Box();
    content->setAxis(brls::Axis::COLUMN);
    content->setWidth(width);
    content->setHeight(470);

    auto* scroll = new brls::ScrollingFrame();
    scroll->setWidth(width - 20);
    scroll->setHeight(390);
    auto* list = new brls::Box();
    list->setAxis(brls::Axis::COLUMN);
    list->setWidthPercentage(100);
    list->setHeight(brls::View::AUTO);
    scroll->addView(list);
    content->addView(scroll);

    auto* dialog = new brls::Dialog(content);

    if (accounts.empty()) {
        auto* label = new brls::Label();
        label->setWidth(width - 40);
        label->setHeight(80);
        label->setFontSize(18);
        label->setTextColor(brls::Application::getTheme()["font/grey"]);
        label->setText("wiliwili/mine/login/empty"_i18n);
        list->addView(label);
    } else {
        for (size_t i = 0; i < accounts.size(); i++) {
            auto* cell = new brls::DetailCell();
            cell->setText(accounts[i].name.empty() ? accounts[i].mid : accounts[i].name);
            cell->setDetailText(accounts[i].mid == current ? "wiliwili/mine/login/current"_i18n : accounts[i].mid);
            cell->registerClickAction([this, dialog, i](...) -> bool {
                dialog->close([this, i]() { this->switchAccount(i); });
                return true;
            });
            list->addView(cell);
        }
    }

    dialog->addButton("wiliwili/mine/login/add"_i18n,
                      [this, dialog]() { dialog->close([this]() { this->startQrLogin(); }); });
    dialog->addButton("wiliwili/mine/login/logout"_i18n, []() {
        ProgramConfig::instance().setCookie({});
        brls::Application::getPlatform()->exitToHomeMode(false);
        Application::quit();
    });
    dialog->addButton("hints/cancel"_i18n, []() {});
    dialog->open();
}

void MineTab::switchAccount(size_t index) {
    auto& accounts = ProgramConfig::instance().getAccounts();
    if (index >= accounts.size() || accounts[index].cookie.empty()) return;

    if (!ProgramConfig::instance().activateAccount(index)) return;

    bilibili::HTTP::COOKIES = cpr::Cookies{false};
    for (const auto& [key, value] : accounts[index].cookie) {
        bilibili::HTTP::COOKIES.emplace_back({key, value});
    }
    bilibili::HTTP::HEADERS["cookie"] = bilibili::HTTP::getEncodedCookie(bilibili::HTTP::COOKIES);

    this->loginCb.fire(bilibili::LoginInfo::SUCCESS);
    brls::Application::notify("wiliwili/mine/login/switched"_i18n);
}

void MineTab::startQrLogin() {
    ProgramConfig::instance().setCookie({});
    bilibili::HTTP::COOKIES = cpr::Cookies{false};
    bilibili::HTTP::HEADERS.erase("cookie");
    this->onUserNotLogin();

    auto* qrDialog = new brls::Dialog(MineQrLogin::create(this->loginCb));
    qrDialog->addButton("hints/cancel"_i18n, []() {});
    qrDialog->open();
}

void MineTab::onUserInfo(const bilibili::UserResult& data) {
    ProgramConfig::instance().saveCurrentAccount(data.name, data.face, data.mid);

    boxGotoUserSpace->registerAction(
        "hints/ok"_i18n, BUTTON_A,
        [this](View*) -> bool {
            this->showAccountDialog();
            return true;
        },
        false, false, SOUND_CLICK);

    ASYNC_RETAIN
    brls::sync([ASYNC_TOKEN, data]() {
        ASYNC_RELEASE
        labelUserName->setText(data.name);
        ImageHelper::with(this->imageUserAvater)->load(data.face);
        if (data.sign.empty()) {
            labelSign->setText("这个人很神秘，什么都没有写");
        } else {
            labelSign->setText(data.sign);
        }

        labelCoins->setText(fmt::format("{}", data.coins));
    });
}

void MineTab::onUserDynamicStat(const bilibili::UserDynamicCount& result) {
    ASYNC_RETAIN
    brls::sync([ASYNC_TOKEN, result]() {
        ASYNC_RELEASE
        this->labelDynamic->setText(wiliwili::num2w(result.dyn_num));
    });
}

void MineTab::onUserRelationStat(const bilibili::UserRelationStat& result) {
    ASYNC_RETAIN
    brls::sync([ASYNC_TOKEN, result]() {
        ASYNC_RELEASE
        this->labelFollower->setText(wiliwili::num2w(result.follower));
        this->labelFollowing->setText(wiliwili::num2w(result.following));
    });
}

View* MineTab::create() { return new MineTab(); }