#include <iostream>
#include <cmath>
#include <thread>
#include <chrono>
#include <vector>
#include "RtAudio.h"

const unsigned int SAMPLE_RATE = 44100;
unsigned int BUFFER_FRAMES = 256;
const float AMPLITUDE = 0.8;
const unsigned int FADE_DURATION = 1024;
const int FREQUENCIES[] = {200,300,400,500};
struct Waveform {
    std::vector<float> data;
    unsigned int phase = 0;
    bool done = false;
};

// Audio callback function
int audioCallback(void *outputBuffer, void *, unsigned int nBufferFrames,
                  double, RtAudioStreamStatus, void *userData) {
    float *buffer = static_cast<float *>(outputBuffer);
    Waveform *data = static_cast<Waveform *>(userData);
    int len = data->data.size();
    for (unsigned int i = 0; i < nBufferFrames; ++i) {
        if(data->phase >= len) {
            data->done = true;
            break;
        }
        buffer[i] = data->data.at(data->phase);
        data->phase++;
    }

    return data->done ? 1 : 0; // 1 tells RtAudio to stop stream
}

Waveform generateCosine(float Frequency,float Time){
    Waveform dataTemp;
    float coef = 0,delta = 1.0 / ((float)FADE_DURATION-1);
    for(int i=0;i<FADE_DURATION;i++){
        dataTemp.data.push_back((coef+(delta*i))*AMPLITUDE * (float) cos( ((double)i/(double)SAMPLE_RATE) * M_PI * 2.0 * (float)Frequency ));
    }
    for(int i=FADE_DURATION; i<floor(SAMPLE_RATE*Time) - FADE_DURATION; i++ )
    {
        dataTemp.data.push_back(AMPLITUDE * (float) cos( ((double)i/(double)SAMPLE_RATE) * M_PI * 2.0 * (float)Frequency ));
    }
    coef = 1;
    delta = 1.0 / ((float)FADE_DURATION-1);
    int counter = 0;
    for(int i=floor(SAMPLE_RATE*Time) - FADE_DURATION;i<floor(SAMPLE_RATE*Time);i++){
        counter++;
        dataTemp.data.push_back((coef-(delta*counter))*AMPLITUDE * (float) cos( ((double)i/(double)SAMPLE_RATE) * M_PI * 2.0 * (float)Frequency ));
    }
    return dataTemp;
}

Waveform mixCosines(Waveform data1,Waveform data2){
    Waveform Result;
    int maxI = std::min(data1.data.size(),data2.data.size());
    for(int i=0; i<maxI; i++ )
    {
        Result.data.push_back(data1.data.at(i) + data2.data.at(i));
    }
    return Result;
}

Waveform normalizeWave(Waveform data,int numFrequencies){
    Waveform Result;
    for(float i : data.data)
    {
        Result.data.push_back(i * (1.0/(float)numFrequencies));
    }
    return Result;
}

Waveform mixFrequenciesInVector(std::vector<int> frequencies){
    bool mix = false;
    Waveform data;
    for(int i : frequencies){
        if(mix){
            data = mixCosines(data,generateCosine(i,1));
        }
        else{data = generateCosine(i,1);mix=true;
        }
    }
    data = normalizeWave(data,frequencies.size());
    return data;
}

Waveform translateCodeToFrequencies(std::string code){
    std::vector<int> Freq;
    int numFrequencies = sizeof(FREQUENCIES) / sizeof(FREQUENCIES[0]);
    Waveform temp;
    Waveform Result;
    int mask0 = exp2(numFrequencies) - 1;
    int mask,package,k0;
    for(int i=0;i<code.length();i++){
        mask = mask0;
        for(int j=0;j<8/numFrequencies;j++){
            package = code[i] & mask;
            k0 =j*numFrequencies;
            printf("Package : %d",package);
            for(int k=k0;k<(j+1)*numFrequencies;k++){
                printf("K : %d",k);
                if((package & (1 << k)) == 1 << k){
                    Freq.push_back(FREQUENCIES[k-k0]);
                    printf("Frekvencija : %d/n",FREQUENCIES[k-k0]);
                }
            }
            mask = mask << numFrequencies;
            temp = mixFrequenciesInVector(Freq);
            Result.data.insert(Result.data.end(),temp.data.begin(),temp.data.end());
            Freq.clear();
        }
    }
    return Result;

}



void play(std::string code) {
    RtAudio dac;
    if (dac.getDeviceCount() < 1) {
        std::cerr << "No audio devices found!\n";
        exit(1);
    }

    Waveform data;
    data = translateCodeToFrequencies(code);
    RtAudio::StreamParameters params;
    params.deviceId = dac.getDefaultOutputDevice();
    params.nChannels = 1;
    params.firstChannel = 0;

    try {
        dac.openStream(&params, nullptr, RTAUDIO_FLOAT32, SAMPLE_RATE, &BUFFER_FRAMES, &audioCallback, &data);
        dac.startStream();

        // Wait for playback to finish
        while (dac.isStreamRunning()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        dac.closeStream();
    } catch (const std::exception &e) {
        std::cerr << "Stream error: " << e.what() << std::endl;
        exit(1);
    }
}

int main() {
    std::cout << "Playing 200 Hz..." << std::endl;
    play("STefan");

    std::cout << "Done." << std::endl;
    return 0;
}
