#include "game.hpp"

using namespace std;

// Open the media file and wait for its ready event before playback
bool Game::openAudio(AudioTrack &track) {
	track.events.Attach(new MediaEvents);
	if (FAILED(MFPCreateMediaPlayer(
	        path(track.file).c_str(), FALSE, 0, track.events.Get(), nullptr, track.player.GetAddressOf()))) {
		return false;
	}
	track.player->SetVolume(clamp(track.volume, 0, 100) / 100.f);
	track.playing = false;
	return true;
}

// Replace the previous track when a sound reuses its channel name
void Game::sound(const string &file, const string &alias, bool loop, int volume) {
	if (file.empty()) {
		return;
	}
	if (const auto previous = audioTracks.find(alias); previous != audioTracks.end()) {
		previous->second.player->Shutdown();
		audioTracks.erase(previous);
	}
	AudioTrack track{};
	track.file = file;
	track.volume = volume;
	track.loop = loop;
	if (openAudio(track)) {
		audioTracks.emplace(alias, move(track));
	}
}

void Game::pauseMusic(const string &channel, bool paused) {
	const auto track = audioTracks.find("music" + channel);
	if (track != audioTracks.end()) {
		track->second.paused = paused;
	}
}

// Reopen looped audio when Windows reports that a track has stopped
void Game::updateAudio() {
	for (auto trackEntry = audioTracks.begin(); trackEntry != audioTracks.end();) {
		auto &track = trackEntry->second;
		if (track.events->failed || (!track.loop && track.events->ended)) {
			track.player->Shutdown();
			trackEntry = audioTracks.erase(trackEntry);
			continue;
		}
		if (track.events->ended && !track.paused) {
			track.player->Shutdown();
			track.player.Reset();
			track.events.Reset();
			if (!openAudio(track)) {
				trackEntry = audioTracks.erase(trackEntry);
				continue;
			}
		}
		if (track.events->ready && !track.events->ended && track.playing == track.paused) {
			if (track.paused) {
				if (SUCCEEDED(track.player->Pause())) {
					track.playing = false;
				}
			} else {
				track.player->SetVolume(clamp(track.volume, 0, 100) / 100.f);
				if (SUCCEEDED(track.player->Play())) {
					track.playing = true;
				}
			}
		}
		++trackEntry;
	}
}
