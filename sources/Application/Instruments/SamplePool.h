
#ifndef _SAMPLE_POOL_H_
#define _SAMPLE_POOL_H_

#include "Foundation/T_Singleton.h"
#include "WavFile.h"
#include "Application/Model/Song.h"
#include "Foundation/Observable.h"

#define MAX_PIG_SAMPLES MAX_SAMPLEINSTRUMENT_COUNT

enum SamplePoolEventType {
	SPET_INSERT,
	SPET_DELETE
} ;

struct SamplePoolEvent: public I_ObservableData {
	SamplePoolEventType type_ ;
	int index_ ;
} ;

enum SampleLoadResult {
    SLOAD_OK = 0,
    SLOAD_ERR_MAX_SAMPLES = 1,
    SLOAD_ERR_MAX_SOUNDFONTS = 2,
    SLOAD_ERR_INVALID_DIR = 4,
    SLOAD_ERR_INPUT_FILE = 5,
    SLOAD_ERR_OUTPUT_FILE = 6,
};

class SamplePool: public T_Singleton<SamplePool>,public Observable {
public:
  unsigned int Load();
  void Sort();
  SamplePool();
  void Reset();
  ~SamplePool();
  SoundSource *GetSource(int i);
  char **GetNameList();
  int GetNameListSize();
  int ImportSample(Path &path);
  int RegisterRecordedSample(Path &path);
  // Caller stops playback and holds the mixer lock. Takes ownership of both
  // pointers.
  void InstallEditedSample(int index, char *name, SoundSource *source);
  // int InsertSample(const std::string& sampleName, bool imported, std::string
  // fi);
  void PurgeSample(int i);
  const char *GetSampleLib();

protected:
  int loadSample(const char *path);
  int loadSoundFont(const char *path);
  int count_;
  char *names_[MAX_PIG_SAMPLES];
  SoundSource *wav_[MAX_PIG_SAMPLES];
};

#endif
