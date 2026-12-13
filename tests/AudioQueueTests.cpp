// Host SDL queue regression; dummy driver exercises the real SDL queue API.
#include "AudioOutput.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"Audio queue line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){setenv("SDL_AUDIODRIVER","dummy",1);cipher::AudioOutput out;
 if(!out.ready()){std::puts("SDL dummy audio unavailable");return 77;}
 std::array<int16_t,1024> samples{};samples.fill(200);
 CHECK(!out.primed()&&out.queued_samples()==0);
 out.push(samples.data(),samples.size());CHECK(!out.primed()&&out.queued_samples()==1024);
 out.push(samples.data(),samples.size());CHECK(out.primed());
 out.clear();CHECK(!out.primed()&&out.queued_samples()==0);
 out.push(samples.data(),samples.size());CHECK(!out.primed()&&out.queued_samples()==1024);
 out.push(samples.data(),samples.size());CHECK(out.primed());
 out.clear();CHECK(!out.primed()&&out.queued_samples()==0);
 std::puts("SDL startup prefill and clear/re-prime PASS");}
