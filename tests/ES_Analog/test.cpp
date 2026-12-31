#include <Arduino.h>
#include <ES32Lab.h>
#include <ES_Analog.h>
#include <driver/adc.h>
#include <stdio.h>
#include <stdlib.h>
#include <type_traits>
#include <utility>
#include <assert.h>
#undef assert
#define assert(x) do { if (!(x)) { fprintf(stderr,"Falha na linha %d: %s\n",__LINE__,#x); exit(1); } } while (false)

using ADC = ES_Analog;

// Contrato público 0.3.0. Os três atalhos devem ser do tipo Filter.
static_assert(std::is_same<typename std::remove_cv<decltype(ADC_MEAN)>::type, ADC::Filter>::value, "ADC_MEAN");
static_assert(std::is_same<typename std::remove_cv<decltype(ADC_TRIMMED)>::type, ADC::Filter>::value, "ADC_TRIMMED");
static_assert(std::is_same<typename std::remove_cv<decltype(ADC_MEDIAN)>::type, ADC::Filter>::value, "ADC_MEDIAN");
static_assert(std::is_same<decltype(std::declval<const ADC&>().read()), uint16_t>::value, "read");
static_assert(std::is_same<decltype(std::declval<const ADC&>().readDetails()), ADC::Reading>::value, "readDetails");
static_assert(std::is_same<decltype(std::declval<const ADC&>().readMilliVolts()), uint16_t>::value, "readMilliVolts");

static bool nominal;
static const ADC::Filter choices[] = {ADC_MEAN, ADC_TRIMMED, ADC_MEDIAN};
int mode=1, initCalls=0, conversionCalls=0;
static int gotPin, setupCalls, reads;
static uint16_t stream[64];
static int idx;
static unsigned long nCases;
static unsigned long pollCases;
static int rawCalls, mapCalls, mapFailure, rawFailure;

uint16_t analogRead(uint8_t pin) {
    gotPin=pin; ++reads;
    return stream[(idx++) % 64];
}
int digitalPinToAnalogChannel(uint8_t pin) {
    ++mapCalls;
    if(mapFailure) return mapFailure;
    return pin<36 ? pin-28 : pin-36;
}
int adc1_get_raw(adc1_channel_t channel) {
    ++rawCalls;
    if(rawFailure) return -1;
    gotPin=channel<4?36+channel:28+channel;
    return stream[(idx++) % 64];
}
void analogSetPinAttenuation(uint8_t pin, adc_attenuation_t a) {
    ++setupCalls;
    assert(pin==gotPin && a==ADC_11db);
}
unsigned convert(unsigned x) {
    ++conversionCalls;
    return mode==3 ? 65535 : mode==4 ? x+137 : x;
}
static void fill(uint16_t value) {
    idx=0;
    for(unsigned i=0;i<64;++i) stream[i]=value;
}
static bool same(const ADC::Reading &x,const ADC::Reading &y) {
    return x.flags==y.flags && x.raw==y.raw && x.minRaw==y.minRaw &&
           x.maxRaw==y.maxRaw && x.milliVolts==y.milliVolts &&
           x.factoryMilliVolts==y.factoryMilliVolts;
}
static void incremental(ADC &a,ADC &b) {
    ADC::Batch batch;
    ADC::Reading out;
    assert(a.begin(3,ADC::MEAN) && b.begin(3,ADC::MEAN));
    fill(300);
    assert(!a.poll(batch,out) && !a.poll(batch,out));
    fill(800);
    assert(!b.poll(batch,out) && !b.poll(batch,out) && b.poll(batch,out));
    assert(out.raw==800 && out.minRaw==800 && out.maxRaw==800 && gotPin==P36);
    fill(1300);
    assert(!b.poll(batch,out) && !a.poll(batch,out));
    assert(!a.poll(batch,out) && a.poll(batch,out) && gotPin==P35);
    assert(out.raw==1300);
    assert(!a.poll(batch,out) && !a.poll(batch,out));
    assert(a.begin(2,ADC::MEAN));
    fill(450);
    assert(!a.poll(batch,out) && a.poll(batch,out) && out.raw==450);
    assert(!a.poll(batch,out) && a.begin(2,ADC::TRIMMED));
    fill(725);
    assert(!a.poll(batch,out) && a.poll(batch,out) && out.raw==725);
    assert(!a.poll(batch,out));
    fill(5280);
    assert(a.poll(batch,out) && out.flags==ADC::BAD_INPUT);
    fill(937);
    assert(!a.poll(batch,out) && a.poll(batch,out) && out.raw==937);
    assert(!a.poll(batch,out) && !a.begin(0));
    assert(a.poll(batch,out) && !out.valid() && out.flags==ADC::BAD_INPUT);
    ADC::Batch batch2;
    assert(a.begin(3,ADC::MEAN));
    for(int i=0;i<3;++i){
        fill(300);
        assert(a.poll(batch,out)==(i==2));
        if(i==2)assert(out.raw==300);
        fill(1720);
        assert(b.poll(batch2,out)==(i==2));
        if(i==2)assert(out.raw==1720);
    }
}
// O resultado esperado usa ordenação completa em outra área de memória.
// Para médias e medianas, o arredondamento de referência é feito em double.
static int compareSamples(const void *a, const void *b) {
    return int(*static_cast<const uint16_t*>(a)) - int(*static_cast<const uint16_t*>(b));
}
static int expectedRaw(const uint16_t *input, int count, ADC::Filter filter,
                       uint16_t &lowest, uint16_t &highest) {
    uint16_t sorted[64];
    for (int i=0; i<count; ++i) sorted[i]=input[i];
    qsort(sorted, count, sizeof(sorted[0]), compareSamples);
    lowest=sorted[0]; highest=sorted[count-1];
    if (filter==ADC::MEDIAN) {
        return int((sorted[(count-1)/2]+sorted[count/2])/2.0+0.5);
    }
    const int omit=(filter==ADC::TRIMMED && count>=3);
    double total=0;
    for (int i=omit; i<count-omit; ++i) total+=sorted[i];
    return int(total/(count-2*omit)+0.5);
}

// Casos determinísticos seguidos de séries pseudoaleatórias reprodutíveis.
static uint16_t sampleAt(int run, int i, int n, uint32_t &state) {
    state=state*1664525u+1013904223u;
    const uint16_t random=(state>>16)&4095;
    switch (run) {
        case 0: return 4095;
        case 1: return 0;
        case 2: return i==0 ? 0 : 1600;
        case 3: return i==n-1 ? 4095 : 1600;
        case 4: return (i&1) ? 0 : 4095;
        case 5: return (i&1) ? 4095 : 0;
        case 6: return 200+31*i;
        case 7: return 200+31*(n-1-i);
        case 8: return 800;
        case 9: return i<n/2 ? 1050 : 1051;
        case 10: return i<n/2 ? 151 : 2449;
        case 11: return (i%3) ? 1023 : 3071;
        case 12: return i==n/2 ? 2100 : (i&1) ? 149 : 150;
        case 13: return i==n/2 ? 150 : (i&1) ? 2450 : 2451;
        case 14: return i<n/2 ? 400+i*50 : 400+(n-i)*50;
        case 15: return i==0 ? 4095 : i==n-1 ? 0 : 888;
        case 16: return 795+(random%11);
        case 17: return (random&1) ? 499 : 2000;
        case 18: return 4094-(random%4);
        case 19: return 1+(random%4);
        default: return random;
    }
}

static void filters(ADC &a) {
    uint32_t state=654321;
    ADC::Batch batch;
    ADC::Reading out;
    out.raw=2222;
    for (int count=1; count<=64; ++count) {
        for (int run=0; run<64; ++run) {
            for (int i=0; i<count; ++i) stream[i]=sampleAt(run,i,count,state);
            for (ADC::Filter filter: choices) {
                assert(a.begin(count,filter));
                uint16_t lo, hi;
                const int expected=expectedRaw(stream,count,filter,lo,hi);
                idx=0;
                int conv=conversionCalls;
                const auto r=a.readDetails();
                assert(idx==count && gotPin==P35);
                if (r.raw!=expected) {
                    fprintf(stderr,"n=%d filtro=%d serie=%d esperado=%d recebido=%u\n",
                            count,int(filter),run,expected,unsigned(r.raw));
                    assert(false);
                }
                assert(r.minRaw==lo && r.maxRaw==hi);
                const bool clipped=(lo==0 || hi==4095);
                const bool atRail=(expected==0 || expected==4095);
                assert(bool(r.flags & ADC::CLIPPED)==clipped);
                assert(bool(r.flags & ADC::DEFAULT_VREF)==nominal);
                assert(conversionCalls==conv+int(!atRail));
                if (atRail) {
                    assert(!r.valid() && r.factoryMilliVolts==ADC::INVALID);
                    assert(r.flags & (expected==0 ? ADC::LOW_RANGE : ADC::HIGH_RANGE));
                } else if (expected>3300) {
                    assert((r.flags & ADC::CAL_ERROR) && !r.valid());
                } else {
                    assert(r.valid() && r.factoryMilliVolts==expected && r.milliVolts==expected);
                    assert(bool(r.flags & ADC::LOW_RANGE)==(expected<150));
                    assert(bool(r.flags & ADC::HIGH_RANGE)==(expected>2450));
                }
                assert(r.inRange()==(!clipped && expected>=150 && expected<=2450));
                idx=0;
                conv=conversionCalls;
                assert(a.read()==expected && idx==count && conversionCalls==conv);
                idx=0;
                assert(a.readMilliVolts()==r.milliVolts && idx==count);
                assert(conversionCalls==conv+int(!atRail));
                const auto last=out;
                conv=conversionCalls;
                idx=0;
                for (int i=0; i<count-1; ++i) {
                    assert(!a.poll(batch,out) && idx==i+1 && same(last,out));
                }
                // O reset deve reiniciar contador, soma, extremos e amostras.
                batch.reset();
                idx=0;
                for (int i=0; i<count; ++i) {
                    const bool ready=a.poll(batch,out);
                    assert(ready==(i==count-1) && idx==i+1);
                    if (!ready) assert(same(last,out) && conv==conversionCalls);
                }
                assert(same(r,out) && conversionCalls==conv+int(!atRail));
                ++pollCases;
                ++nCases;
            }
        }
    }
}

// Todos os empates de meia contagem, inclusive os dois extremos do ADC.
static void medianTies(ADC &a) {
    assert(a.begin(2,ADC_MEDIAN));
    ADC::Batch batch;
    ADC::Reading out;
    for (int v=0; v<4095; ++v) {
        idx=0;
        stream[v&1]=v;
        stream[1-(v&1)]=v+1;
        const int conv=conversionCalls;
        assert(a.read()==v+1 && conversionCalls==conv && idx==2);
        idx=0;
        assert(!a.poll(batch,out) && a.poll(batch,out));
        assert(out.raw==v+1 && out.minRaw==v && out.maxRaw==v+1);
        assert(bool(out.flags&ADC::CLIPPED)==(v==0 || v==4094));
        ++nCases;
    }
}

static void medianErrors(ADC &a) {
    assert(a.begin(64,ADC_MEDIAN));
    ADC::Batch batch;
    ADC::Reading out;
    for (int pos=0; pos<64; ++pos) {
        const uint16_t spikes[]={0,4095,4096};
        for (uint16_t spike: spikes) {
            fill(900); stream[pos]=spike;
            const int conv=conversionCalls;
            assert(a.read()==(spike>4095 ? ADC::INVALID : 900));
            assert(conversionCalls==conv);
            idx=0;
            auto r=a.readDetails();
            if (spike>4095) {
                assert(!r.valid() && (r.flags&ADC::BAD_INPUT));
            } else {
                assert(r.raw==900 && r.milliVolts==900 && r.valid() && !r.inRange());
                assert(r.flags&ADC::CLIPPED);
            }
            idx=0;
            ADC::Point point{200,210};
            assert(!a.capturePoint(900,point));
            assert(point.measuredMv==200 && point.referenceMv==210);
            idx=0;
            const int stop=(spike>4095 ? pos : 63);
            for (int i=0; i<=stop; ++i) assert(a.poll(batch,out)==(i==stop));
            assert(same(r,out));
            fill(830);
            for (int i=0; i<64; ++i) assert(a.poll(batch,out)==(i==63));
            assert(out.minRaw==830 && out.maxRaw==830 && out.raw==830 && out.inRange());
            ++nCases;
        }
    }
}

// Dois pinos em andamento simultâneo. Uma leitura bloqueante no mesmo canal
// não pode sobrescrever a janela parcial mantida pelo chamador.
static void medianChannels(ADC &a, ADC &b) {
    ADC::Batch left, right;
    ADC::Reading outA, outB;
    uint32_t state=785412;
    for (int na=1; na<=64; ++na) {
        const int nb=65-na;
        assert(a.begin(na,ADC::MEDIAN) && b.begin(nb,ADC_MEDIAN));
        uint16_t sa[64], sb[64];
        for (int i=0;i<na;++i) sa[i]=sampleAt(20,i,na,state);
        for (int i=0;i<nb;++i) sb[i]=sampleAt(20,i,nb,state);
        uint16_t la,ha,lb,hb;
        const int ma=expectedRaw(sa,na,ADC_MEDIAN,la,ha);
        const int mb=expectedRaw(sb,nb,ADC_MEDIAN,lb,hb);
        for (int i=0; i<na || i<nb; ++i) {
            if (i<na) {
                fill(sa[i]);
                assert(a.poll(left,outA)==(i+1==na) && idx==1 && gotPin==P35);
            }
            if (i<nb) {
                fill(sb[i]);
                assert(b.poll(right,outB)==(i+1==nb) && idx==1 && gotPin==P36);
            }
            if (i==0) {
                fill(731); assert(a.read()==731);
                fill(1983); assert(b.readDetails().milliVolts==1983);
            }
        }
        assert(outA.raw==ma && outA.minRaw==la && outA.maxRaw==ha);
        assert(outB.raw==mb && outB.minRaw==lb && outB.maxRaw==hb);
        ++nCases;
    }
    // Reaproveitamento forçado do mesmo Batch com sinal, pino ou filtro novo.
    assert(a.begin(4,ADC_MEDIAN) && b.begin(4,ADC_MEDIAN));
    fill(23);
    assert(!a.poll(left,outA) && !a.poll(left,outA) && !a.poll(left,outA));
    fill(1990);
    for (int i=0;i<4;++i) assert(b.poll(left,outB)==(i==3));
    assert(outB.raw==1990 && outB.minRaw==1990);
    fill(2300); assert(!a.poll(left,outA));
    assert(a.begin(4,ADC_MEAN));
    fill(440);
    for (int i=0;i<4;++i) assert(a.poll(left,outA)==(i==3));
    assert(outA.raw==440 && outA.maxRaw==440);
    assert(!a.poll(left,outA) && a.begin(4,ADC_MEDIAN));
    fill(290);
    for (int i=0;i<4;++i) assert(a.poll(left,outA)==(i==3));
    assert(outA.raw==290 && outA.maxRaw==290);
}

static void calibratedFilters(ADC &a) {
    const uint16_t signal[]={210,220,230,235,240,310,500,800};
    for (int i=0; i<8; ++i) stream[i]=signal[i];
    assert(a.begin());
    idx=0;
    assert(a.read()==289 && idx==8); // TRIMMED, oito amostras por padrão.
    mode=4;
    assert(a.setCalibration({200,225},{2000,2025}));
    ADC::Batch batch;
    ADC::Reading out;
    for (ADC::Filter filter: choices) {
        assert(a.begin(8,filter));
        const int raw=(filter==ADC_MEAN ? 343 : filter==ADC_TRIMMED ? 289 : 238);
        idx=0;
        int conv=conversionCalls;
        assert(a.read()==raw && idx==8 && conversionCalls==conv);
        idx=0;
        const auto r=a.readDetails();
        assert(r.raw==raw && r.factoryMilliVolts==raw+137 && r.milliVolts==raw+162);
        assert(r.inRange() && idx==8 && conversionCalls==conv+1);
        idx=0;
        assert(a.readMilliVolts()==raw+162 && idx==8 && conversionCalls==conv+2);
        idx=0;
        ADC::Point p{};
        assert(a.capturePoint(500,p) && p.measuredMv==raw+137 && p.referenceMv==500);
        idx=0;
        for (int i=0; i<8; ++i) assert(a.poll(batch,out)==(i==7));
        assert(same(out,r));
        ++nCases;
    }
    mode=3;
    idx=0;
    const int conv=conversionCalls;
    assert(a.read()==238 && conversionCalls==conv);
    idx=0;
    assert(a.readMilliVolts()==ADC::INVALID);
    a.clearCalibration();
    mode=0;
}
static void calibration(ADC &a) {
    ADC::Batch batch;
    ADC::Reading outPoll;
    assert(a.begin(1));fill(250);
    static const ADC::Point p[]={{200,205},{601,620},{2301,2260},{3200,3075}};
    assert(a.setCalibration(p,4));
    assert(!a.setCalibration(nullptr,2));
    assert(!a.setCalibration(p,1));
    assert(!a.setCalibration(p,256));
    const ADC::Point dup[]={{200,208},{200,209}};
    const ADC::Point rev[]={{200,208},{250,201}};
    const ADC::Point out[]={{200,205},{4000,2450}};
    const ADC::Point out2[]={{200,205},{3200,3301}};
    assert(!a.setCalibration(dup,2) && !a.setCalibration(rev,2));
    assert(!a.setCalibration(out,2) && !a.setCalibration(out2,2));
    int j=1;
    for(int v=1;v<=3300;++v) {
        fill(v);
        auto r=a.readDetails();
        assert(a.poll(batch,outPoll) && same(r,outPoll));
        assert(r.factoryMilliVolts==v);
        assert(bool(r.flags&ADC::LOW_RANGE)==(v<150));
        assert(bool(r.flags&ADC::HIGH_RANGE)==(v>2450));
        ++nCases;
        if(v<200 || v>3200) {
            assert(!r.valid() && !r.inRange() && (r.flags&ADC::OUTSIDE_CAL));
            continue;
        }
        while(v>p[j].measuredMv) ++j;
        const auto &x=p[j-1],&y=p[j];
        const double expected=x.referenceMv+double(v-x.measuredMv)*(y.referenceMv-x.referenceMv)/(y.measuredMv-x.measuredMv);
        const double delta=r.milliVolts-expected;
        assert(r.valid() && delta>=-0.500000001 && delta<=0.500000001);
    }
    ADC::Point many[255];
    for(int i=0;i<255;i++) many[i]={(uint16_t)(i*12),(uint16_t)(i*12+4)};
    assert(a.setCalibration(many,255));
    for(int v=1;v<=254*12;v++) {
        fill(v);assert(a.readMilliVolts()==v+4);++nCases;
    }
    a.clearCalibration();
    assert(a.readMilliVolts()==254*12);
}
// As duas formas de ajuste devem preservar o último ajuste válido em erro,
// inclusive ao mudar do armazenamento interno para o externo ou vice-versa.
static void keepCurve(ADC &a, uint16_t expected) {
    fill(1000);
    assert(a.hasCalibration() && a.readMilliVolts()==expected);
    assert(!a.setCalibration({300,305},{300,1800}));
    assert(!a.setCalibration({300,305},{200,1800}));
    assert(!a.setCalibration({300,305},{1500,305}));
    assert(!a.setCalibration({300,305},{1500,304}));
    assert(!a.setCalibration({300,305},{3301,1800}));
    assert(!a.setCalibration({300,305},{1800,3301}));
    static const ADC::Point bad[]={{300,305},{1400,1405},{1700,1405}};
    assert(!a.setCalibration(bad,3));
    assert(!a.setCalibration(nullptr,3));
    assert(a.hasCalibration() && a.readMilliVolts()==expected);
}
static void ownedCalibration(bool factory) {
    ADC src(P35);
    assert(!src.hasCalibration() && !src.usesFactoryCalibration());
    assert(src.begin(1) && src.usesFactoryCalibration()==factory);
    ADC::Point pair[]={{200,205},{2300,2260}};
    assert(src.setCalibration(pair,2));
    // Os dois pontos devem permanecer válidos após sobrescrever a origem.
    pair[0]={400,425}; pair[1]={1900,1950};
    fill(200);
    assert(src.readMilliVolts()==205);
    const ADC copy(src);
    ADC assigned(P36);
    assigned=src;
    assert(src.setCalibration({200,230},{2300,2330}));
    keepCurve(src,1030);
    fill(200);
    assert(copy.readMilliVolts()==205 && assigned.readMilliVolts()==205);
    assert(gotPin==P35 && copy.hasCalibration() && assigned.hasCalibration());
    static const ADC::Point table[]={{150,151},{1000,1007},{2400,2490}};
    assert(src.setCalibration(table,3));
    keepCurve(src,1007);
    ADC tableCopy=src;
    assert(src.setCalibration({200,205},{2300,2260}));
    assert(!src.begin(0) && !src.usesFactoryCalibration() && src.hasCalibration());
    assert(src.begin(1) && src.usesFactoryCalibration()==factory);
    keepCurve(tableCopy,1007);
    tableCopy.clearCalibration();
    assert(!tableCopy.hasCalibration() && tableCopy.readMilliVolts()==1000);
    ADC::Batch batch;
    ADC::Reading polled;
    for(int mv=1;mv<=3300;++mv) {
        fill(mv);
        const auto r=src.readDetails();
        assert(src.poll(batch,polled) && same(r,polled));
        assert(same(r,copy.readDetails()) && same(r,assigned.readDetails()));
        assert(r.factoryMilliVolts==mv);
        if(mv<200 || mv>2300) {
            assert(!r.valid() && (r.flags & ADC::OUTSIDE_CAL));
        } else {
            const int expected=int(205.5+double(mv-200)*2055/2100);
            assert(r.inRange() && r.milliVolts==expected);
        }
        ++nCases;
    }
    assert(src.setCalibration({0,0},{3300,3300}));
    fill(3300); assert(src.readMilliVolts()==3300);
    src.clearCalibration();
    src.clearCalibration();
    fill(200);
    assert(!src.hasCalibration() && src.usesFactoryCalibration()==factory);
    assert(src.readMilliVolts()==200 && copy.readMilliVolts()==205);
}
static void rejected(const ADC &a,uint16_t ref) {
    ADC::Point out{935,920};
    assert(!a.capturePoint(ref,out));
    assert(out.measuredMv==935 && out.referenceMv==920);
}
static void capturePoints(bool factory) {
    ADC a(P35);
    rejected(a,1000);
    assert(!a.usesFactoryCalibration() && a.begin(1));
    assert(a.usesFactoryCalibration()==factory);
    fill(1200);
    ADC::Point out{};
    assert(a.capturePoint(1180,out) && !a.hasCalibration());
    assert(out.measuredMv==1200 && out.referenceMv==1180);
    assert(a.setCalibration({400,425},{1900,1925}));
    for(int ref=0;ref<=3301;++ref) {
        fill(900);
        if(ref<150 || ref>2450) rejected(a,ref);
        else {
            assert(a.capturePoint(ref,out));
            assert(out.measuredMv==900 && out.referenceMv==ref && idx==1);
        }
        ++nCases;
    }
    rejected(a,ADC::INVALID);
    // A curva anterior não deve limitar a faixa da próxima calibração.
    for(int mv=1;mv<=3300;++mv) {
        fill(mv);
        if(mv<150 || mv>2450) rejected(a,900);
        else {
            assert(a.capturePoint(900,out));
            assert(out.measuredMv==mv && out.referenceMv==900 && idx==1);
        }
        ++nCases;
    }
    assert(a.begin(5,ADC::TRIMMED));
    fill(0); rejected(a,1000);
    fill(4095); rejected(a,1000);
    fill(4096); rejected(a,1000);
    fill(900); stream[0]=0; rejected(a,1000);
    fill(900); stream[2]=4095; rejected(a,1000);
    fill(900); mode=3; rejected(a,1000);
    // Simule um desvio para distinguir leitura bruta, mV de fábrica e mV corrigidos.
    mode=4;
    fill(900);
    stream[0]=100; stream[1]=810; stream[2]=920; stream[3]=970; stream[4]=1000;
    // Média das três amostras centrais igual a 900 e saída do driver igual a 1037.
    assert(a.capturePoint(1100,out) && idx==5);
    assert(out.measuredMv==1037 && out.referenceMv==1100);
    for(int i=5;i<10;++i) stream[i]=1120;
    assert(a.capturePoint(1170,out) && idx==10);
    assert(out.measuredMv==1257 && out.referenceMv==1170);
    assert(a.hasCalibration() && a.readMilliVolts()==1062);
    mode=0;
    assert(a.usesFactoryCalibration()==factory);
}
int main(int argc,char**) {
    ADC a(P35), b(P36);
    nominal=argc==2;
    assert(ADC_MEAN==ADC::MEAN && ADC_TRIMMED==ADC::TRIMMED && ADC_MEDIAN==ADC::MEDIAN);
    assert(!a.usesFactoryCalibration() && !b.usesFactoryCalibration());
    assert(!ADC::Reading().valid());
    assert(!a.readDetails().valid() && a.read()==ADC::INVALID);
    assert(!ADC(31).begin() && !ADC(40).begin() && !ADC(-1).begin() && !ADC(288).begin());
    assert(!a.begin(0) && !a.begin(65) && !a.begin(256));
    assert(!a.begin(5,static_cast<ADC::Filter>(7)));
    assert(reads==0 && setupCalls==0 && initCalls==0);
    assert(!a.begin(1) && initCalls==1 && reads==0);
    assert(!a.usesFactoryCalibration());
    mode=argc==2?2:0;
    assert(a.begin(1) && b.begin(1) && initCalls==2 && reads==2 && setupCalls==2);
    fill(200);
    auto r=b.readDetails();
    assert(r.valid() && r.inRange() && bool(r.flags&ADC::DEFAULT_VREF)==(mode==2) && gotPin==P36);
    fill(4096);
    assert(a.readDetails().flags&ADC::BAD_INPUT);
    mode=3;fill(1000);
    assert(a.readDetails().flags&ADC::CAL_ERROR);
    mode=0;
    filters(a);
    assert(pollCases==12288 && nCases==12288);
    medianTies(a);
    medianErrors(a);
    medianChannels(a,b);
    calibratedFilters(a);
    assert(nCases==16642);
    calibration(a);
    incremental(a,b);
    assert(nCases==22990);
    ownedCalibration(argc!=2);
    capturePoints(argc!=2);
    assert(nCases==32892);
#if ESP_ARDUINO_VERSION_MAJOR == 2 && !ES_ANALOG_USE_ARDUINO_READ
    assert(mapCalls>0 && rawCalls>mapCalls && reads==setupCalls);
    mapFailure=-1;
    assert(a.read()==ADC::INVALID);
    mapFailure=8;
    assert(a.readDetails().flags&ADC::BAD_INPUT);
    mapFailure=0;
    rawFailure=1;
    assert(a.readDetails().flags&ADC::BAD_INPUT);
    rawFailure=0;
#else
    assert(mapCalls==0 && rawCalls==0 && reads>setupCalls);
#endif
    assert(!a.begin(0) && !a.readDetails().valid());
    assert(initCalls==2);
    printf("Core %d, %s, Vref %s: %lu casos OK, incluindo %lu lotes nos 3 filtros, 4095 empates, 192 recortes/erros, 64 pares de canais, 3 testes de filtros calibrados, 6348 casos de tabela, 3300 de copia e 6602 de capturePoint.\n",ESP_ARDUINO_VERSION_MAJOR,rawCalls?"adc1_get_raw":"analogRead",argc==2?"nominal":"eFuse",nCases,pollCases);
}
