//
// Local video browser / player
//

#pragma once

#include <string>

#include <borealis/core/activity.hpp>
#include <borealis/core/bind.hpp>

namespace brls {
class Box;
class Label;
class ScrollingFrame;
}  // namespace brls

class ButtonClose;

class LocalVideoActivity : public brls::Activity {
public:
    CONTENT_FROM_XML_RES("activity/local_video_activity.xml");

    LocalVideoActivity() = default;

    void onContentAvailable() override;

    /// Folder that local videos are read from.
    static std::string getVideoDir();

private:
    BRLS_BIND(ButtonClose, closebtn, "button/close");
    BRLS_BIND(brls::ScrollingFrame, scroll, "local/video/scroll");
    BRLS_BIND(brls::Box, list, "local/video/list");
    BRLS_BIND(brls::Label, pathLabel, "local/video/path");

    void reload();
};
