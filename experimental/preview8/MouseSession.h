#pragma once
#include <array>
#include <atomic>
#include <mutex>
#include <cstdint>
#include <algorithm>
// 0.1 ms buckets, overflow bucket >= 200 ms; exact peak retained.
class MouseSession {
 std::mutex lock;
 struct Hist { std::array<uint64_t,2001> bins{}; uint64_t n=0,peak=0; void add(uint64_t us){++bins[std::min<uint64_t>(2000,us/100)];++n;peak=std::max(peak,us);} uint64_t p(unsigned q) const {if(!n)return 0;uint64_t rank=(n*q+99)/100,sum=0;for(unsigned i=0;i<bins.size();++i){sum+=bins[i];if(sum>=rank)return i*100;}return 0;} };
 Hist transfer, end, jitter, queue;
 std::atomic<uint64_t> replaced{0}, skipped{0};
 uint64_t errors=0, overruns=0;
public:
 struct Stats {uint64_t n,p95,p99,peak,end95,end99,endPeak,jitter95,replaced,skipped,errors,overruns,queue95,queue99,queuePeak;};
 void replace(){replaced.fetch_add(1,std::memory_order_relaxed);}
 void skip(){skipped.fetch_add(1,std::memory_order_relaxed);}
 void record(uint64_t t,uint64_t e,uint64_t j,bool paced,bool ok,bool over){std::lock_guard<std::mutex> g(lock);if(over)++overruns;if(!ok){++errors;return;}transfer.add(t);end.add(e);queue.add(e>=t?e-t:0);if(paced)jitter.add(j);}
 Stats get(){std::lock_guard<std::mutex> g(lock);return {transfer.n,transfer.p(95),transfer.p(99),transfer.peak,end.p(95),end.p(99),end.peak,jitter.p(95),replaced.load(std::memory_order_relaxed),skipped.load(std::memory_order_relaxed),errors,overruns,queue.p(95),queue.p(99),queue.peak};}
 void reset(){std::lock_guard<std::mutex> g(lock);transfer={};end={};jitter={};queue={};replaced=0;skipped=0;errors=overruns=0;}
};
