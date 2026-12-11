/**
 * @file ImGuiNotify.hpp
 * @brief A header-only library for creating toast notifications with ImGui.
 * 
 * Based on imgui-notify by patrickcjk
 * https://github.com/patrickcjk/imgui-notify
 * 
 * @version 0.0.3 by TyomaVader
 * @date 07.07.2024
 */

#ifndef IMGUI_NOTIFY
#define IMGUI_NOTIFY

#pragma once

#if !defined(IMGUI_NOTIFY_DONT_INCLUDE_STL)
#include <vector>			// Vector for storing notifications list
#include <string>
#include <chrono>			// For the notifications timed dissmiss
#include <functional>		// For storing the code, which executest on the button click in the notification
#endif

#if !defined(IMGUI_NOTIFY_FONT_AWESOME_6_INCLUDE_PATH)
#define IMGUI_NOTIFY_FONT_AWESOME_6_INCLUDE_PATH "IconsFontAwesome6.h"
#endif

#if !defined(IMGUI_NOTIFY_IMGUI_INCLUDE_PATH)
#define IMGUI_NOTIFY_IMGUI_INCLUDE_PATH "imgui.h"
#endif

#if !defined(IMGUI_NOTIFY_IMGUI_INTERNAL_INCLUDE_PATH)
#define IMGUI_NOTIFY_IMGUI_INTERNAL_INCLUDE_PATH "imgui_internal.h"
#endif

#include IMGUI_NOTIFY_IMGUI_INCLUDE_PATH
#include IMGUI_NOTIFY_IMGUI_INTERNAL_INCLUDE_PATH


#include IMGUI_NOTIFY_FONT_AWESOME_6_INCLUDE_PATH

#if defined(__cpp_if_constexpr)
#define IMGUI_NOTIFY_CONSTEXPR_IF if constexpr
#else
#define IMGUI_NOTIFY_CONSTEXPR_IF if
#endif







/**
 * CONFIGURATION SECTION Start
*/

#define IMGUI_NOTIFY_MAX_MSG_LENGTH				4096		// Max message content length
#define IMGUI_NOTIFY_PADDING_X					20.f		// Bottom-left X padding
#define IMGUI_NOTIFY_PADDING_Y					20.f		// Bottom-left Y padding
#define IMGUI_NOTIFY_PADDING_MESSAGE_Y			10.f		// Padding Y between each message
#define IMGUI_NOTIFY_FADE_IN_OUT_TIME				150			// Fade in and out duration
#define IMGUI_NOTIFY_DEFAULT_DISMISS				3000		// Auto dismiss after X ms (default, applied only of no data provided in constructors)
#define IMGUI_NOTIFY_OPACITY						0.8f		// 0-1 Toast opacity
#define IMGUI_NOTIFY_USE_SEPARATOR 				false 		// If true, a separator will be rendered between the title and the content
#define IMGUI_NOTIFY_USE_DISMISS_BUTTON			true		// If true, a dismiss button will be rendered in the top right corner of the toast
#define IMGUI_NOTIFY_RENDER_LIMIT					5			// Max number of toasts rendered at the same time. Set to 0 for unlimited

// Warning: Requires ImGui docking with multi-viewport enabled
#ifndef IMGUI_NOTIFY_RENDER_OUTSIDE_MAIN_WINDOW
#define IMGUI_NOTIFY_RENDER_OUTSIDE_MAIN_WINDOW	true		// If true, the notifications will be rendered in the corner of the monitor, otherwise in the corner of the main window
#endif

#ifndef IMGUI_NOTIFY_DEFAULT_POS
#define IMGUI_NOTIFY_DEFAULT_POS					ImGuiToastPos::BottomRight
#endif

/**
 * CONFIGURATION SECTION End
*/








static const ImGuiWindowFlags IMGUI_NOTIFY_DEFAULT_TOAST_FLAGS = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoFocusOnAppearing;

#define IMGUI_NOTIFY_NULL_OR_EMPTY(str)		(!str || !strlen(str))
#define IMGUI_NOTIFY_FORMAT(fn, format, ...)	if (format) {va_list args; va_start(args, format); fn(format, args, ##__VA_ARGS__); va_end(args);}

enum class ImGuiToastType : uint8_t
{
    None,
    Success,
    Warning,
    Error,
    Info,
    COUNT
};

enum class ImGuiToastPhase : uint8_t
{
    FadeIn,
    Wait,
    FadeOut,
    Expired,
    COUNT
};

enum class ImGuiToastPos : uint8_t
{
    TopLeft,
    TopCenter,
    TopRight,
    BottomLeft,
    BottomCenter,
    BottomRight,
    Center,
    COUNT
};


/**
 * @brief The rectangle toasts are laid out in.
 */
enum class ImGuiToastAnchor : uint8_t
{
    /// Monitor the main viewport sits on. Requires multiviewport. Default when IMGUI_NOTIFY_RENDER_OUTSIDE_MAIN_WINDOW == true.
    Monitor,
    /// Work area of the main viewport.
    MainViewport,
    /// Work area of the viewport provided by the user.
    Viewport,
    /// Area of an ImGui window provided by the user.
    Window,
    COUNT
};

#if IMGUI_NOTIFY_RENDER_OUTSIDE_MAIN_WINDOW
#define IMGUI_NOTIFY_DEFAULT_ANCHOR ImGuiToastAnchor::Monitor
#else
#define IMGUI_NOTIFY_DEFAULT_ANCHOR ImGuiToastAnchor::MainViewport
#endif

/**
 * @brief Where and how the toast stack is laid out.
 */
struct ImGuiToastRenderConfig
{
    ImGuiToastAnchor    anchor = IMGUI_NOTIFY_DEFAULT_ANCHOR;

    // Viewport ID when anchor is ImGuiToastAnchor::Viewport, window ID when it is ImGuiToastAnchor::Window.
    ImGuiID             targetId = 0;

    ImVec2              padding = ImVec2(IMGUI_NOTIFY_PADDING_X, IMGUI_NOTIFY_PADDING_Y);
    float               spacing = IMGUI_NOTIFY_PADDING_MESSAGE_Y;

    // Constrain toast size to the anchor area.
    bool                constrainToAnchor = true;

    // Hold a toast on screen while the cursor is hovering over it.
    bool                pauseOnHover = true;
};

namespace ImGui
{
    // Default config used by RenderNotifications().
    inline ImGuiToastRenderConfig notificationConfig;

    // Applied to toasts on construction.
    inline ImGuiToastPos defaultNotificationPos = IMGUI_NOTIFY_DEFAULT_POS;
}

/**
 * @brief A class for creating toast notifications with ImGui.
 */
class ImGuiToast
{
private:
    unsigned int                                id = 0;
    ImGuiWindowFlags							flags = IMGUI_NOTIFY_DEFAULT_TOAST_FLAGS;

    ImGuiToastType								type = ImGuiToastType::None;
    ImGuiToastPos								position = ImGui::defaultNotificationPos;
    ImGuiTextBuffer								title;
    ImGuiTextBuffer								content;

    int											dismissTime = IMGUI_NOTIFY_DEFAULT_DISMISS;

    double		                                creationTime = 0.0;

    std::function<void()>						onButtonPress = nullptr; // A lambda variable, which will be executed when button in notification is pressed
    ImGuiTextBuffer 							buttonLabel;

    static inline unsigned int                  nextToastId = 1;

private:
    // Setters

    inline void setTitle(const char* format, va_list args)
    {
        this->title.clear();
        this->title.appendfv(format, args);
    }

    inline void setContent(const char* format, va_list args)
    {
        this->content.clear();
        this->content.appendfv(format, args);
    }

    inline void setButtonLabel(const char* format, va_list args)
    {
        this->buttonLabel.clear();
        this->buttonLabel.appendfv(format, args);
    }

public:

    /**
     * @brief Set the title of the toast notification.
     *
     * @param format The format string for the title.
     * @param ... The arguments for the format string.
     */
    inline void setTitle(const char* format, ...)
    {
        IMGUI_NOTIFY_FORMAT(this->setTitle, format);
    }

    /**
     * @brief Set the content of the toast notification.
     *
     * @param format The format string for the content.
     * @param ... The arguments for the format string.
     */
    inline void setContent(const char* format, ...)
    {
        IMGUI_NOTIFY_FORMAT(this->setContent, format);
    }

    /**
     * @brief Set the type of the toast notification.
     *
     * @param type The type of the toast notification.
     */
    inline void setType(const ImGuiToastType& type)
    {
        IM_ASSERT(type < ImGuiToastType::COUNT);
        this->type = type;
    };

    /**
     * @brief Set the corner this toast notification is anchored to.
     *
     * @param position The position of the toast notification.
     */
    inline void setPosition(const ImGuiToastPos &position) {
        IM_ASSERT(position < ImGuiToastPos::COUNT);
        this->position = position;
    }

    /**
     * @brief Set the ImGui window flags for the notification.
     *
     * @param flags ImGui window flags to set.
     */
    inline void setWindowFlags(const ImGuiWindowFlags& flags)
    {
        this->flags = flags;
    }

    /**
     * @brief Set the function to run on the button click in the notification.
     *
     * @param onButtonPress std::fuction or lambda expression, which contains the code for execution.
    */
    inline void setOnButtonPress(const std::function<void()>& onButtonPress)
    {
        this->onButtonPress = onButtonPress;
    }

    /**
     * @brief Set the label for the button in the notification.
     *
     * @param format The format string for the label.
     * @param ... The arguments for the format string.
    */
    inline void setButtonLabel(const char* format, ...)
    {
        IMGUI_NOTIFY_FORMAT(this->setButtonLabel, format);
    }

    /**
     * @brief Postpone the dismissal of this toast.
     *
     * @param seconds How much longer to keep the toast around.
     */
    void delayDismiss(const float seconds)
    {
        this->creationTime += static_cast<double>(seconds);

        // Bring fading out toast back
        const float fadeOutStart = static_cast<float>(IMGUI_NOTIFY_FADE_IN_OUT_TIME) + static_cast<float>(this->dismissTime);
        const float elapsed = getElapsedTime();

        if (elapsed > fadeOutStart)
        {
            this->creationTime += static_cast<double>(elapsed - fadeOutStart) / 1000.0;
        }
    }

public:
    // Getters

    /**
     * @brief Get the identifier of this toast, unique for as long as it is alive.
     *
     * @return unsigned int The identifier of the toast notification.
     */
    unsigned int getId() const
    {
        return this->id;
    }

    /**
     * @brief Get the title of the toast notification.
     *
     * @return const char* The title of the toast notification.
     */
    inline const char* getTitle() const
    {
        return this->title.c_str();
    };

    /**
     * @brief Get the default title of the toast notification based on its type.
     *
     * @return const char* The default title of the toast notification.
     */
    inline const char* getDefaultTitle() const
    {
        if (!strlen(this->title.c_str()))
        {
            switch (this->type)
            {
            case ImGuiToastType::None:
                return nullptr;
            case ImGuiToastType::Success:
                return "Success";
            case ImGuiToastType::Warning:
                return "Warning";
            case ImGuiToastType::Error:
                return "Error";
            case ImGuiToastType::Info:
                return "Info";
            default:
                return nullptr;
            }
        }

        return this->title.c_str();
    };

    /**
     * @brief Get the type of the toast notification.
     *
     * @return ImGuiToastType The type of the toast notification.
     */
    inline ImGuiToastType getType()
    {
        return this->type;
    };

    /**
     * @brief Get the corner of the anchor rectangle this toast is pinned to.
     *
     * @return ImGuiToastPos The position of the toast notification.
     */
    ImGuiToastPos getPosition() const
    {
        return this->position;
    }

    /**
     * @brief Get the color of the toast notification based on its type.
     *
     * @return ImVec4 The color of the toast notification.
     */
    inline ImVec4 getColor()
    {
        switch (this->type)
        {
        case ImGuiToastType::None:
            return {255, 255, 255, 255}; // White
        case ImGuiToastType::Success:
            return {0, 255, 0, 255}; // Green
        case ImGuiToastType::Warning:
            return {255, 255, 0, 255}; // Yellow
        case ImGuiToastType::Error:
            return {255, 0, 0, 255}; // Error
        case ImGuiToastType::Info:
            return {0, 157, 255, 255}; // Blue
        default:
            return {255, 255, 255, 255}; // White
        }
    }

    /**
     * @brief Get the icon of the toast notification based on its type.
     *
     * @return const char* The icon of the toast notification.
     */
    inline const char* getIcon()
    {
        switch (this->type)
        {
        case ImGuiToastType::None:
            return nullptr;
        case ImGuiToastType::Success:
            return ICON_FA_CIRCLE_CHECK; // Font Awesome 6
        case ImGuiToastType::Warning:
            return ICON_FA_TRIANGLE_EXCLAMATION; // Font Awesome 6
        case ImGuiToastType::Error:
            return ICON_FA_CIRCLE_EXCLAMATION; // Font Awesome 6
        case ImGuiToastType::Info:
            return ICON_FA_CIRCLE_INFO; // Font Awesome 6
        default:
            return nullptr;
        }
    }

    /**
     * @brief Get the content of the toast notification.
     *
     * @return char* The content of the toast notification.
     */
    inline const char* getContent() const
    {
        return this->content.c_str();
    };

    /**
     * @brief Get the elapsed time in milliseconds since the creation of the object.
     *
     * @return int64_t The elapsed time in milliseconds.
     * @throws An exception with the message "Unsupported platform" if the platform is not supported.
     */
    inline float getElapsedTime()
    {
        return (float)((ImGui::GetTime() - this->creationTime) * 1000.0);
    }

    /**
     * @brief Get the current phase of the toast notification based on the elapsed time since its creation.
     *
     * @return ImGuiToastPhase The current phase of the toast notification.
     *         - ImGuiToastPhase::FadeIn: The notification is fading in.
     *         - ImGuiToastPhase::Wait: The notification is waiting to be dismissed.
     *         - ImGuiToastPhase::FadeOut: The notification is fading out.
     *         - ImGuiToastPhase::Expired: The notification has expired and should be removed.
     */
    inline ImGuiToastPhase getPhase()
    {
        const float elapsed = getElapsedTime();

        if (elapsed > IMGUI_NOTIFY_FADE_IN_OUT_TIME + this->dismissTime + IMGUI_NOTIFY_FADE_IN_OUT_TIME)
        {
            return ImGuiToastPhase::Expired;
        } else
        if (elapsed > IMGUI_NOTIFY_FADE_IN_OUT_TIME + this->dismissTime)
        {
            return ImGuiToastPhase::FadeOut;
        } else
        if (elapsed > IMGUI_NOTIFY_FADE_IN_OUT_TIME)
        {
            return ImGuiToastPhase::Wait;
        } else
        {
            return ImGuiToastPhase::FadeIn;
        }
    }

    /**
     * Returns the percentage of fade for the notification.
     * @return The percentage of fade for the notification.
     */
    inline float getFadePercent()
    {
        const ImGuiToastPhase phase = getPhase();
        const float elapsed = getElapsedTime();

        if (phase == ImGuiToastPhase::FadeIn)
        {
            return (elapsed / static_cast<float>(IMGUI_NOTIFY_FADE_IN_OUT_TIME)) * IMGUI_NOTIFY_OPACITY;
        } else
        if (phase == ImGuiToastPhase::FadeOut)
        {
            return (1.f - ((elapsed - static_cast<float>(IMGUI_NOTIFY_FADE_IN_OUT_TIME) - static_cast<float>(this->dismissTime)) / static_cast<float>(IMGUI_NOTIFY_FADE_IN_OUT_TIME))) * IMGUI_NOTIFY_OPACITY;
        }

        return 1.f * IMGUI_NOTIFY_OPACITY;
    }

    /**
     * @return ImGui window flags for the notification.
    */
    inline ImGuiWindowFlags getWindowFlags()
    {
        return this->flags;
    }

    /**
     * @return The function, which is executed on the button click in the notification.
    */
    inline std::function<void()> getOnButtonPress()
    {
        return this->onButtonPress;
    }

    /**
     * @return The label on the button in notification.
    */
    inline const char* getButtonLabel()
    {
        return this->buttonLabel.c_str();
    }

public:
    // Constructors

    /**
     * @brief Creates a new ImGuiToast object with the specified type and dismiss time.
     *
     * @param type The type of the toast.
     * @param dismissTime The time in milliseconds after which the toast should be dismissed. Default is IMGUI_NOTIFY_DEFAULT_DISMISS.
     */
    ImGuiToast(ImGuiToastType type, int dismissTime = IMGUI_NOTIFY_DEFAULT_DISMISS)
    {
        IM_ASSERT(type < ImGuiToastType::COUNT);

        this->id = nextToastId++;
        this->type = type;
        this->dismissTime = dismissTime;

        this->creationTime = ImGui::GetTime();
    }

    /**
     * @brief Constructor for creating an ImGuiToast object with a specified type and message format.
     *
     * @param type The type of the toast message.
     * @param format The format string for the message.
     * @param ... The variable arguments to be formatted according to the format string.
     */
    ImGuiToast(ImGuiToastType type, const char* format, ...) : ImGuiToast(type)
    {
        IMGUI_NOTIFY_FORMAT(this->setContent, format);
    }

    /**
     * @brief Constructor for creating a new ImGuiToast object with a specified type, dismiss time, and content format.
     *
     * @param type The type of the toast message.
     * @param dismissTime The time in milliseconds before the toast message is dismissed.
     * @param format The format string for the content of the toast message.
     * @param ... The variable arguments to be formatted according to the format string.
     */
    ImGuiToast(ImGuiToastType type, int dismissTime, const char* format, ...) : ImGuiToast(type, dismissTime)
    {
        IMGUI_NOTIFY_FORMAT(this->setContent, format);
    }

    /**
     * @brief Constructor for creating a new ImGuiToast object with a specified type, dismiss time, title format, content format and a button.
     *
     * @param type The type of the toast message.
     * @param dismissTime The time in milliseconds before the toast message is dismissed.
     * @param buttonLabel The label for the button.
     * @param onButtonPress The lambda function to be executed when the button is pressed.
     * @param format The format string for the content of the toast message.
     * @param ... The variable arguments to be formatted according to the format string.
     */
    ImGuiToast(ImGuiToastType type, int dismissTime, const char* buttonLabel, const std::function<void()>& onButtonPress, const char* format, ...) : ImGuiToast(type, dismissTime)
    {
        IMGUI_NOTIFY_FORMAT(this->setContent, format);

        this->onButtonPress = onButtonPress;
        this->setButtonLabel(buttonLabel);
    }
};

namespace ImGui
{
    inline std::vector<ImGuiToast> notifications;
    /**
     * Inserts a new notification into the notification queue.
     * @param toast The notification to be inserted.
     */
    inline void InsertNotification(const ImGuiToast& toast)
    {
        notifications.push_back(toast);
    }

    /**
     * @brief Removes a notification from the list of notifications.
     *
     * @param index The index of the notification to remove.
     */
    inline void RemoveNotification(int index)
    {
        notifications.erase(notifications.begin() + index);
    }

    inline bool GetNotificationAnchorRect(const ImGuiToastRenderConfig& config, ImRect& outRect, ImGuiID& outViewportId)
    {
        outViewportId = 0;

        switch (config.anchor)
        {
        case ImGuiToastAnchor::Window:
        {
            const ImGuiWindow* const window = FindWindowByID(config.targetId);

            if (window == nullptr)
            {
                break;
            }

            if (window->Collapsed || window->Hidden || !window->WasActive)
            {
                return false;
            }

            outRect = window->InnerRect;
            outViewportId = (window->Viewport != nullptr) ? window->Viewport->ID : 0;
            return true;
        }
        case ImGuiToastAnchor::Viewport:
        {
            const ImGuiViewport* const viewport = FindViewportByID(config.targetId);

            if (viewport == nullptr)
            {
                break;
            }

            outRect = ImRect(viewport->WorkPos, ImVec2(viewport->WorkPos.x + viewport->WorkSize.x, viewport->WorkPos.y + viewport->WorkSize.y));
            outViewportId = viewport->ID;
            return true;
        }
        case ImGuiToastAnchor::Monitor:
        {
            const ImGuiPlatformIO& platformIO = GetPlatformIO();
            const short mainMonitorId = static_cast<ImGuiViewportP*>(GetMainViewport())->PlatformMonitor;

            if (mainMonitorId < 0 || mainMonitorId >= platformIO.Monitors.Size)
            {
                break;
            }

            const ImGuiPlatformMonitor& monitor = platformIO.Monitors[mainMonitorId];

            outRect = ImRect(monitor.WorkPos, ImVec2(monitor.WorkPos.x + monitor.WorkSize.x, monitor.WorkPos.y + monitor.WorkSize.y));
            return true;
        }
        default:
            break;
        }

        const ImGuiViewport* const mainViewport = GetMainViewport();

        outRect = ImRect(mainViewport->WorkPos, ImVec2(mainViewport->WorkPos.x + mainViewport->WorkSize.x, mainViewport->WorkPos.y + mainViewport->WorkSize.y));
        outViewportId = mainViewport->ID;
        return true;
    }

    inline void GetNotificationPlacement(const ImGuiToastPos position, const ImRect& anchorRect, const ImVec2& padding, const float offset, ImVec2& outPos, ImVec2& outPivot)
    {
        const float left = anchorRect.Min.x + padding.x;
        const float centerX = (anchorRect.Min.x + anchorRect.Max.x) * 0.5f;
        const float right = anchorRect.Max.x - padding.x;

        const float top = anchorRect.Min.y + padding.y + offset;
        const float bottom = anchorRect.Max.y - padding.y - offset;
        const float centerY = (anchorRect.Min.y + anchorRect.Max.y) * 0.5f + offset;

        switch (position)
        {
        case ImGuiToastPos::TopLeft:
            outPos = ImVec2(left, top);
            outPivot = ImVec2(0.0f, 0.0f);
            return;
        case ImGuiToastPos::TopCenter:
            outPos = ImVec2(centerX, top);
            outPivot = ImVec2(0.5f, 0.0f);
            return;
        case ImGuiToastPos::TopRight:
            outPos = ImVec2(right, top);
            outPivot = ImVec2(1.0f, 0.0f);
            return;
        case ImGuiToastPos::BottomLeft:
            outPos = ImVec2(left, bottom);
            outPivot = ImVec2(0.0f, 1.0f);
            return;
        case ImGuiToastPos::BottomCenter:
            outPos = ImVec2(centerX, bottom);
            outPivot = ImVec2(0.5f, 1.0f);
            return;
        case ImGuiToastPos::Center:
            outPos = ImVec2(centerX, centerY);
            outPivot = ImVec2(0.5f, 0.5f);
            return;
        case ImGuiToastPos::BottomRight:
        default:
            outPos = ImVec2(right, bottom);
            outPivot = ImVec2(1.0f, 1.0f);
            return;
        }
    }

    /**
     * Renders all notifications in the given vector, into the current ImGui context.
     * Each notification is rendered as a toast window with a title, content and an optional icon.
     * If a notification is expired, it is removed from the vector.
     * Owning the vector lets each ImGui context keep its own toasts instead of sharing the global list.
     */
    inline void RenderNotifications(std::vector<ImGuiToast> &notifications, const ImGuiToastRenderConfig &config) {
        ImRect anchorRect;
        ImGuiID anchorViewportId = 0;
        const bool anchorVisible = GetNotificationAnchorRect(config, anchorRect, anchorViewportId);

        float heights[static_cast<size_t>(ImGuiToastPos::COUNT)] = {};

        ImVector<int> expired;

        int renderedCount = 0;

        for (size_t i = 0; i < notifications.size(); ++i)
        {
            ImGuiToast* currentToast = &notifications[i];

            // Remove toast if expired
            if (currentToast->getPhase() == ImGuiToastPhase::Expired)
            {
                expired.push_back(static_cast<int>(i));
                continue;
            }

            // Anchor window is off screen - keep ageing the toasts but draw nothing
            if (!anchorVisible)
            {
                continue;
            }

            #if IMGUI_NOTIFY_RENDER_LIMIT > 0
                if (renderedCount >= IMGUI_NOTIFY_RENDER_LIMIT)
                {
                    continue;
                }
            #endif

            ++renderedCount;

            // Get icon, title and other data
            const char* icon = currentToast->getIcon();
            const char* title = currentToast->getTitle();
            const char* content = currentToast->getContent();
            const char* defaultTitle = currentToast->getDefaultTitle();
            const float opacity = currentToast->getFadePercent(); // Get opacity based of the current phase

            // Window rendering
            ImVec4 textColor = currentToast->getColor();
            textColor.w = opacity;

            // Generate new unique name for this toast
            char windowName[32];
            ImFormatString(windowName, IM_ARRAYSIZE(windowName), "##TOAST%u", currentToast->getId());

            //PushStyleColor(ImGuiCol_Text, textColor);
            SetNextWindowBgAlpha(opacity);

            const ImGuiToastPos toastPos = currentToast->getPosition();
            float& height = heights[static_cast<size_t>(toastPos)];

            ImVec2 toastWindowPos;
            ImVec2 toastWindowPivot;
            GetNotificationPlacement(toastPos, anchorRect, config.padding, height, toastWindowPos, toastWindowPivot);

            // Pin the toast into the anchor's viewport
            if (anchorViewportId != 0)
            {
                SetNextWindowViewport(anchorViewportId);
            }

            SetNextWindowPos(toastWindowPos, ImGuiCond_Always, toastWindowPivot);

            if (config.constrainToAnchor)
            {
                SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), ImVec2(ImMax(1.0f, anchorRect.GetWidth() - config.padding.x * 2.0f), ImMax(1.0f, anchorRect.GetHeight() - config.padding.y * 2.0f)));
            }

            // Set notification window flags
            IMGUI_NOTIFY_CONSTEXPR_IF (!IMGUI_NOTIFY_USE_DISMISS_BUTTON && currentToast->getOnButtonPress() == nullptr)
            {
                currentToast->setWindowFlags(IMGUI_NOTIFY_DEFAULT_TOAST_FLAGS | ImGuiWindowFlags_NoInputs);
            }

            Begin(windowName, nullptr, currentToast->getWindowFlags());

            // Render over all other windows
            BringWindowToDisplayFront(GetCurrentWindow());

            // Hold the toast while the cursor is over it
            if (config.pauseOnHover && IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem))
            {
                currentToast->delayDismiss(GetIO().DeltaTime);
            }

            // Here we render the toast content
            {
                PushTextWrapPos(GetContentRegionAvail().x); // We want to support multi-line text, so we wrap after reaching the end of the notification window

                bool wasTitleRendered = false;

                // If an icon is set
                if (!IMGUI_NOTIFY_NULL_OR_EMPTY(icon))
                {
                    //Text(icon); // Render icon text
                    TextColored(textColor, "%s", icon);
                    wasTitleRendered = true;
                }

                // If a title is set
                if (!IMGUI_NOTIFY_NULL_OR_EMPTY(title))
                {
                    // If a title and an icon is set, we want to render on same line
                    if (!IMGUI_NOTIFY_NULL_OR_EMPTY(icon))
                        SameLine();

                    Text("%s", title); // Render title text
                    wasTitleRendered = true;
                } else
                if (!IMGUI_NOTIFY_NULL_OR_EMPTY(defaultTitle))
                {
                    if (!IMGUI_NOTIFY_NULL_OR_EMPTY(icon))
                        SameLine();

                    Text("%s", defaultTitle); // Render default title text (ImGuiToastType_Success -> "Success", etc...)
                    wasTitleRendered = true;
                }

                // If a dismiss button is enabled
                if (IMGUI_NOTIFY_USE_DISMISS_BUTTON)
                {
                    // If a title or content is set, we want to render the button on the same line
                    if (wasTitleRendered || !IMGUI_NOTIFY_NULL_OR_EMPTY(content))
                    {
                        SameLine();
                    }

                    // Render the dismiss button on the top right corner
                    // NEEDS TO BE REWORKED
                    float scale = 0.8f;

                    if (CalcTextSize(content).x > GetContentRegionAvail().x)
                    {
                        scale = 0.8f;
                    }

                    SetCursorPosX(GetCursorPosX() + (GetWindowSize().x - GetCursorPosX()) * scale);

                    // If the button is pressed, we want to remove the notification.
                    if (Button(ICON_FA_XMARK))
                    {
                        expired.push_back((int)i);
                    }
                }

                // In case ANYTHING was rendered in the top, we want to add a small padding so the text (or icon) looks centered vertically
                if (wasTitleRendered && !IMGUI_NOTIFY_NULL_OR_EMPTY(content))
                {
                    SetCursorPosY(GetCursorPosY() + 5.f); // Must be a better way to do this!!!!
                }

                // If a content is set
                if (!IMGUI_NOTIFY_NULL_OR_EMPTY(content))
                {
                    if (wasTitleRendered)
                    {
                        #if IMGUI_NOTIFY_USE_SEPARATOR
                            Separator();
                        #endif
                    }

                    Text("%s", content); // Render content text
                }

                // If a button is set
                if (currentToast->getOnButtonPress() != nullptr)
                {
                    // If the button is pressed, we want to execute the lambda function
                    if (Button(currentToast->getButtonLabel()))
                    {
                        currentToast->getOnButtonPress()();
                    }
                }

                PopTextWrapPos();
            }

            // Save height for next toasts
            height += GetWindowHeight() + config.spacing;

            // End
            End();
        }

        for (int i = expired.Size - 1; i >= 0; --i) { notifications.erase(notifications.begin() + expired[i]); }
    }

    /**
     * Renders the global notifications vector.
     */
    inline void RenderNotifications(const ImGuiToastRenderConfig &config) { RenderNotifications(notifications, config); }

    inline void RenderNotifications() {
        RenderNotifications(notificationConfig);
    }
}

#endif
