  // SDL requests bytes of interleaved stereo. The mixer uses separate channels.
  static void SDLCALL feed(void *data, SDL_AudioStream *stream, int bytes, int) {
    auto &audio = *static_cast<Audio *>(data);
    float l[512], r[512], pcm[1024];
    while (bytes > 0) {
      int n = std::min(512, (bytes + 7) / 8);
      audio.Mixer::render(l, r, n);
      for (int i = 0; i < n; ++i) {
        pcm[2*i] = l[i];
        pcm[2*i+1] = r[i];
      }
      if (!SDL_PutAudioStreamData(stream, pcm, n * 8)) break;
      bytes -= n * 8;
    }
  }
  void start() {
    prepare();
    radio.start((double)(time(nullptr) % 90000));
    SDL_AudioSpec format{SDL_AUDIO_F32, 2, (int)SR};
    unit = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &format, feed, this);
    if (!unit || !SDL_ResumeAudioStreamDevice(unit)) SDL_Log("Audio unavailable: %s", SDL_GetError());
  }
  void stop() {
    if (unit) SDL_DestroyAudioStream(unit);
    unit = nullptr;
