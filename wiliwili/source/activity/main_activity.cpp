/*
    Copyright 2020-2021 natinusala

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/

#include <string>

#include <borealis/core/touch/tap_gesture.hpp>

#ifdef _WIN32
#include <windows.h>
#endif

#include "activity/main_activity.hpp"
#include "activity/local_video_activity.hpp"
#include "utils/activity_helper.hpp"
#include "utils/dialog_helper.hpp"
#include "view/custom_button.hpp"
#include "view/auto_tab_frame.hpp"
#include "view/svg_image.hpp"

static void openSimpleLive() {
#ifdef _WIN32
    const char* candidates[] = {
        "D:\\simple\\simple_live_app.exe",
        "simple_live_app.exe",
        "simple_live\\simple_live_app.exe",
        "..\\simple\\simple_live_app.exe",
    };

    std::string path;
    for (const char* candidate : candidates) {
        if (GetFileAttributesA(candidate) != INVALID_FILE_ATTRIBUTES) {
            path = candidate;
            break;
        }
    }

    if (path.empty()) {
        brls::Application::notify("Simple Live not found: D:\\simple\\simple_live_app.exe");
        return;
    }

    std::string dir = path;
    size_t slash    = dir.find_last_of("\\/");
    if (slash != std::string::npos) dir.resize(slash);

    STARTUPINFOA startupInfo{};
    startupInfo.cb = sizeof(startupInfo);
    PROCESS_INFORMATION processInfo{};

    std::string commandLine = "\"" + path + "\"";
    if (CreateProcessA(path.c_str(), commandLine.data(), nullptr, nullptr, FALSE, 0, nullptr, dir.c_str(), &startupInfo,
                       &processInfo)) {
        CloseHandle(processInfo.hThread);
        CloseHandle(processInfo.hProcess);
        brls::Application::notify("Simple Live launching...");
    } else {
        brls::Application::notify("Failed to launch Simple Live");
    }
#else
    brls::Application::notify("Simple Live is only available on Windows");
#endif
}

MainActivity::~MainActivity() { brls::Logger::debug("del MainActivity"); }

void MainActivity::onContentAvailable() {
    this->registerAction(
        "Settings", brls::ControllerButton::BUTTON_BACK,
        [](brls::View* view) -> bool {
            Intent::openSetting();
            return true;
        },
        true);

    this->registerAction(
        "Settings", brls::ControllerButton::BUTTON_START,
        [](brls::View* view) -> bool {
            Intent::openSetting();
            return true;
        },
        true);

    this->settingBtn->registerClickAction([](brls::View* view) -> bool {
        Intent::openSetting();
        return true;
    });

    this->settingBtn->getFocusEvent()->subscribe([this](bool value) {
        SVGImage* image = dynamic_cast<SVGImage*>(this->settingBtn->getChildren()[0]);
        if (!image) return;
        if (value) {
            image->setImageFromSVGRes("svg/ico-setting-activate.svg");
        } else {
            image->setImageFromSVGRes("svg/ico-setting.svg");
        }
    });

    this->simpleLiveBtn->setCustomNavigation([this](brls::FocusDirection direction) {
        if (direction == brls::FocusDirection::RIGHT) {
            return (brls::View*)this->tabFrame->getActiveTab();
        } else if (direction == brls::FocusDirection::UP) {
            return (brls::View*)this->tabFrame->getSidebar();
        } else if (direction == brls::FocusDirection::DOWN) {
            return (brls::View*)this->castBtn;
        }
        return (brls::View*)nullptr;
    });
    this->castBtn->setCustomNavigation([this](brls::FocusDirection direction) {
        if (direction == brls::FocusDirection::RIGHT) {
            return (brls::View*)this->tabFrame->getActiveTab();
        } else if (direction == brls::FocusDirection::UP) {
            return (brls::View*)this->simpleLiveBtn;
        } else if (direction == brls::FocusDirection::DOWN) {
            return (brls::View*)this->localBtn;
        }
        return (brls::View*)nullptr;
    });
    this->localBtn->setCustomNavigation([this](brls::FocusDirection direction) {
        if (direction == brls::FocusDirection::RIGHT) {
            return (brls::View*)this->tabFrame->getActiveTab();
        } else if (direction == brls::FocusDirection::UP) {
            return (brls::View*)this->castBtn;
        } else if (direction == brls::FocusDirection::DOWN) {
            return (brls::View*)this->inboxBtn;
        }
        return (brls::View*)nullptr;
    });
    this->inboxBtn->setCustomNavigation([this](brls::FocusDirection direction) {
        if (tabFrame->getSideBarPosition() == AutoTabBarPosition::LEFT) {
            if (direction == brls::FocusDirection::RIGHT) {
                return (brls::View*)this->tabFrame->getActiveTab();
            } else if (direction == brls::FocusDirection::UP) {
                return (brls::View*)this->localBtn;
            }
        } else if (tabFrame->getSideBarPosition() == AutoTabBarPosition::TOP) {
            if (direction == brls::FocusDirection::DOWN) {
                return (brls::View*)this->tabFrame->getActiveTab();
            } else if (direction == brls::FocusDirection::LEFT) {
                return (brls::View*)this->localBtn;
            }
        }
        return (brls::View*)nullptr;
    });
    this->settingBtn->setCustomNavigation([this](brls::FocusDirection direction) {
        if (tabFrame->getSideBarPosition() == AutoTabBarPosition::LEFT) {
            if (direction == brls::FocusDirection::RIGHT) {
                return (brls::View*)this->tabFrame->getActiveTab();
            } else if (direction == brls::FocusDirection::UP) {
                return (brls::View*)this->inboxBtn;
            }
        } else if (tabFrame->getSideBarPosition() == AutoTabBarPosition::TOP) {
            if (direction == brls::FocusDirection::DOWN) {
                return (brls::View*)this->tabFrame->getActiveTab();
            } else if (direction == brls::FocusDirection::LEFT) {
                return (brls::View*)this->inboxBtn;
            }
        }
        return (brls::View*)nullptr;
    });
    this->settingBtn->addGestureRecognizer(new brls::TapGestureRecognizer(this->settingBtn));

    this->inboxBtn->registerClickAction([](brls::View* view) -> bool {
        if (DialogHelper::checkLogin()) Intent::openInbox();
        return true;
    });

    this->inboxBtn->getFocusEvent()->subscribe([this](bool value) {
        SVGImage* image = dynamic_cast<SVGImage*>(this->inboxBtn->getChildren()[0]);
        if (!image) return;
        if (value) {
            image->setImageFromSVGRes("svg/ico-inbox-activate.svg");
        } else {
            image->setImageFromSVGRes("svg/ico-inbox.svg");
        }
    });
    this->inboxBtn->addGestureRecognizer(new brls::TapGestureRecognizer(this->inboxBtn));

    this->simpleLiveBtn->registerClickAction([](...) -> bool {
        openSimpleLive();
        return true;
    });
    this->simpleLiveBtn->addGestureRecognizer(new brls::TapGestureRecognizer(this->simpleLiveBtn));

    this->castBtn->registerClickAction([](...) -> bool {
        Intent::openDLNA();
        return true;
    });
    this->castBtn->addGestureRecognizer(new brls::TapGestureRecognizer(this->castBtn));

    this->localBtn->registerClickAction([](...) -> bool {
        brls::Application::pushActivity(new LocalVideoActivity());
        return true;
    });
    this->localBtn->addGestureRecognizer(new brls::TapGestureRecognizer(this->localBtn));
}