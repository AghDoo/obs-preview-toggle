// SPDX-License-Identifier: GPL-2.0-only

#include <obs-module.h>
#include <obs-frontend-api.h>
#include <plugin-support.h>
#include <util/config-file.h>

#include <QAction>
#include <QMainWindow>
#include <QPointer>
#include <QStatusBar>

#include "preview-layout.hpp"

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE(PLUGIN_NAME, "en-US")

namespace {

constexpr char panelHotkeyName[] = "obs-preview-toggle.panel";

QWidget *findPreviewCenter(QMainWindow *window)
{
	auto *center = window->centralWidget();
	if (!center || center->objectName() != QStringLiteral("centralwidget"))
		return nullptr;

	auto *preview = center->findChild<QWidget *>(QStringLiteral("preview"));
	auto *container = center->findChild<QWidget *>(QStringLiteral("previewContainer"));
	auto *placeholder = center->findChild<QWidget *>(QStringLiteral("previewDisabledWidget"));
	if (!preview || !container || !container->isAncestorOf(preview) || !placeholder)
		return nullptr;

	return center;
}

class PreviewToggle final : public QObject {
public:
	PreviewToggle(QMainWindow *window, QWidget *previewCenter, QAction *action)
		: center(previewCenter),
		  layout(window, previewCenter),
		  toolsAction(action),
		  statusBar(window->statusBar())
	{
		toolsAction->setCheckable(true);
		connect(toolsAction, &QAction::triggered, this, &PreviewToggle::togglePanel);
		if (auto *config = obs_frontend_get_user_config())
			hidden = config_get_bool(config, PLUGIN_NAME, "Hidden");
		applyLayout(true);

		hotkey = obs_hotkey_register_frontend(
			panelHotkeyName, obs_module_text("ToggleHotkey"),
			[](void *data, obs_hotkey_id, obs_hotkey_t *, bool pressed) {
				if (pressed) {
					auto *controller = static_cast<PreviewToggle *>(data);
					QMetaObject::invokeMethod(controller, &PreviewToggle::togglePanel,
								  Qt::QueuedConnection);
				}
			},
			this);
		loadHotkey();
	}

	~PreviewToggle() override
	{
		if (hotkey != OBS_INVALID_HOTKEY_ID)
			obs_hotkey_unregister(hotkey);
		delete toolsAction.data();
	}

	void loadHotkey()
	{
		auto *profile = obs_frontend_get_profile_config();
		if (!profile || hotkey == OBS_INVALID_HOTKEY_ID)
			return;

		const char *json = config_get_string(profile, "Hotkeys", panelHotkeyName);
		auto *data = json ? obs_data_create_from_json(json) : nullptr;
		auto *bindings = data ? obs_data_get_array(data, "bindings") : nullptr;
		obs_hotkey_load(hotkey, bindings);
		obs_data_array_release(bindings);
		obs_data_release(data);
	}

	void applyLayout(bool stopOnHide)
	{
		if (!center || !toolsAction)
			return;

		// Studio Mode 暫時顯示中央區域，保留使用者的偏好。
		const bool studio = obs_frontend_preview_program_mode_active();
		const bool visible = studio || !hidden;
		toolsAction->setEnabled(!studio);
		toolsAction->setChecked(!visible);
		if (!visible && stopOnHide)
			obs_frontend_set_preview_enabled(false);
		layout.setVisible(visible);
	}

	void checkRendering(const char *event)
	{
		if (!center || !hidden || obs_frontend_preview_program_mode_active())
			return;

		if (!obs_frontend_preview_enabled()) {
			warned = false;
			return;
		}
		if (warned)
			return;

		warned = true;
		obs_log(LOG_WARNING, "Preview area hidden with preview enabled (%s).", event);
		if (statusBar)
			statusBar->showMessage(obs_module_text("RenderingWarning"), 10000);
	}

private:
	void togglePanel()
	{
		if (!center || obs_frontend_preview_program_mode_active())
			return;

		hidden = !hidden;
		warned = false;
		applyLayout(true);
		auto *config = obs_frontend_get_user_config();
		if (config)
			config_set_bool(config, PLUGIN_NAME, "Hidden", hidden);
		if (!config || config_save_safe(config, "tmp", nullptr) != CONFIG_SUCCESS)
			obs_log(LOG_WARNING, "Failed to save preview visibility.");
	}

	QPointer<QWidget> center;
	PreviewLayout layout;
	QPointer<QAction> toolsAction;
	QPointer<QStatusBar> statusBar;
	obs_hotkey_id hotkey = OBS_INVALID_HOTKEY_ID;
	bool hidden = false;
	bool warned = false;
};

bool subscribed = false;
PreviewToggle *controller = nullptr;

void onFrontendEvent(obs_frontend_event event, void *);

void unload()
{
	obs_frontend_remove_event_callback(onFrontendEvent, nullptr);
	subscribed = false;
	delete controller;
	controller = nullptr;
}

void onFrontendEvent(obs_frontend_event event, void *)
{
	if (event == OBS_FRONTEND_EVENT_EXIT) {
		unload();
		return;
	}

	if (event == OBS_FRONTEND_EVENT_FINISHED_LOADING && !controller) {
		auto *window = qobject_cast<QMainWindow *>(static_cast<QWidget *>(obs_frontend_get_main_window()));
		auto *center = window ? findPreviewCenter(window) : nullptr;
		if (!center) {
			obs_log(LOG_WARNING, "Unsupported OBS preview layout; panel controls are unavailable.");
			return;
		}

		auto *action = static_cast<QAction *>(obs_frontend_add_tools_menu_qaction(obs_module_text("ToolMenu")));
		if (action) {
			controller = new PreviewToggle(window, center, action);
			controller->checkRendering("startup");
		}
		return;
	}

	if (!controller)
		return;

	switch (event) {
	case OBS_FRONTEND_EVENT_STUDIO_MODE_ENABLED:
	case OBS_FRONTEND_EVENT_STUDIO_MODE_DISABLED:
		controller->applyLayout(false);
		break;
	case OBS_FRONTEND_EVENT_STREAMING_STARTED:
		controller->checkRendering("streaming started");
		break;
	case OBS_FRONTEND_EVENT_RECORDING_STARTED:
		controller->checkRendering("recording started");
		break;
	case OBS_FRONTEND_EVENT_PROFILE_CHANGED:
		controller->loadHotkey();
		break;
	default:
		break;
	}
}

} // namespace

bool obs_module_load(void)
{
	// 較舊的 OBS SDK 仍可用於連結，但外掛只支援 OBS 33 起的預覽控制。
	if (obs_get_version() < MAKE_SEMANTIC_VERSION(33, 0, 0)) {
		obs_log(LOG_WARNING, "OBS Studio 33 or newer is required.");
		return false;
	}

	obs_frontend_add_event_callback(onFrontendEvent, nullptr);
	subscribed = true;
	obs_log(LOG_INFO, "Loaded version %s (dock resize test)", PLUGIN_VERSION);
	return true;
}

void obs_module_unload(void)
{
	if (subscribed)
		unload();
}
