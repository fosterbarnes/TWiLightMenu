#pragma once

// Request-local presentation only. Launch checks and preparation stay in the browser.
struct ForwarderPresentation {
	bool active = false;
	bool textVisible = false;

	void publishText(bool cleared, bool added) {
		if (cleared) textVisible = false;
		if (added) textVisible = true;
	}
	int brightness(bool fadeIn) const { return textVisible && fadeIn ? 0 : 31; }
	bool darkLoading(bool configured) const { return active || configured; }
};

extern ForwarderPresentation forwarderPresentation;
