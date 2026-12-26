SDK = /Developer/Examples/CoreAudio
AUPUB = $(SDK)/AudioUnits/AUPublic
PUBUTIL = $(SDK)/PublicUtility

CXX = g++-4.0
CXXFLAGS = -arch ppc -mcpu=7450 -maltivec -O3 -std=c++98 -fvisibility=hidden -Wno-deprecated-declarations \
	-I. \
	-I$(AUPUB)/AUBase \
	-I$(AUPUB)/OtherBases \
	-I$(AUPUB)/AUInstrumentBase \
	-I$(AUPUB)/AUCarbonViewBase \
	-I$(AUPUB)/AUViewBase \
	-I$(AUPUB)/Utility \
	-I$(PUBUTIL)

LDFLAGS = -arch ppc -bundle \
	-framework AudioUnit -framework AudioToolbox -framework CoreAudio \
	-framework CoreServices -framework Carbon -framework ApplicationServices \
	-framework CoreFoundation -framework Accelerate

LOCAL_SRCS = DreamACiD_AU.cpp DreamACiD_View.cpp
SDK_SRCS = $(wildcard $(AUPUB)/AUBase/*.cpp) \
	$(AUPUB)/OtherBases/AUMIDIBase.cpp $(AUPUB)/OtherBases/AUOutputBase.cpp $(AUPUB)/OtherBases/MusicDeviceBase.cpp \
	$(wildcard $(AUPUB)/AUInstrumentBase/*.cpp) \
	$(wildcard $(AUPUB)/AUCarbonViewBase/*.cpp) \
	$(wildcard $(AUPUB)/AUViewBase/*.cpp) \
	$(wildcard $(AUPUB)/Utility/*.cpp) \
	$(PUBUTIL)/CAStreamBasicDescription.cpp \
	$(PUBUTIL)/CAVectorUnit.cpp \
	$(PUBUTIL)/CAAudioChannelLayout.cpp \
	$(PUBUTIL)/CAHostTimeBase.cpp \
	$(PUBUTIL)/CAAUParameter.cpp 

ALL_SRCS = $(LOCAL_SRCS) $(SDK_SRCS)
OBJS = $(patsubst %.cpp,build/%.o,$(notdir $(ALL_SRCS)))
VPATH = .:$(AUPUB)/AUBase:$(AUPUB)/OtherBases:$(AUPUB)/AUInstrumentBase:$(AUPUB)/AUCarbonViewBase:$(AUPUB)/AUViewBase:$(AUPUB)/Utility:$(PUBUTIL)

BUNDLE = DreamACiD.component
MACOS_DIR = $(BUNDLE)/Contents/MacOS
RES_DIR = $(BUNDLE)/Contents/Resources

all: $(BUNDLE)

build/%.o: %.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUNDLE): $(OBJS) DreamACiD.r Info.plist LSD.jpg
	@mkdir -p "$(MACOS_DIR)" "$(RES_DIR)"
	$(CXX) $(LDFLAGS) $(OBJS) -o "$(MACOS_DIR)/DreamACiD"
	cp Info.plist "$(BUNDLE)/Contents/Info.plist"
	cp LSD.jpg "$(RES_DIR)/LSD.jpg"
	/usr/bin/Rez -d ppc_YES -F /System/Library/Frameworks -i /Developer/Headers/FlatCarbon -i $(AUPUB)/AUBase -o "$(RES_DIR)/DreamACiD.rsrc" -useDF DreamACiD.r
	/Developer/Tools/SetFile -a B "$(BUNDLE)"

install: $(BUNDLE)
	mkdir -p ~/Library/Audio/Plug-Ins/Components
	rm -rf ~/Library/Audio/Plug-Ins/Components/$(BUNDLE)
	cp -R $(BUNDLE) ~/Library/Audio/Plug-Ins/Components/

clean:
	rm -rf build $(BUNDLE)
