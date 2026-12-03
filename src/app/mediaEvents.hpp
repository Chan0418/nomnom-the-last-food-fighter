#pragma once
#include <mfplay.h>
#include <atomic>

class MediaEvents final : public IMFPMediaPlayerCallback {
  public:
	std::atomic_bool ready{false}, ended{false}, failed{false};
	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **result) override {
		if (!result) {
			return E_POINTER;
		}
		*result = nullptr;
		if (iid != __uuidof(IUnknown) && iid != __uuidof(IMFPMediaPlayerCallback)) {
			return E_NOINTERFACE;
		}
		*result = static_cast<IMFPMediaPlayerCallback *>(this);
		AddRef();
		return S_OK;
	}
	ULONG STDMETHODCALLTYPE AddRef() override {
		return ++refs;
	}
	ULONG STDMETHODCALLTYPE Release() override {
		auto remaining = --refs;
		if (!remaining) {
			delete this;
		}
		return remaining;
	}
	void STDMETHODCALLTYPE OnMediaPlayerEvent(MFP_EVENT_HEADER *info) override {
		if (FAILED(info->hrEvent) || info->eEventType == MFP_EVENT_TYPE_ERROR) {
			failed = true;
		} else if (info->eEventType == MFP_EVENT_TYPE_MEDIAITEM_SET) {
			ready = true;
		} else if (info->eEventType == MFP_EVENT_TYPE_PLAYBACK_ENDED) {
			ended = true;
		}
	}

  private:
	std::atomic_ulong refs{1};
};
