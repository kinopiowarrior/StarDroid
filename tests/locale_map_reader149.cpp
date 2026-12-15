#include "data_loading.h"
#include <jni.h>
#include <string>
static jbyteArray read149(JNIEnv* e,jstring path,jstring name){
    const char* p=e->GetStringUTFChars(path,nullptr),*n=e->GetStringUTFChars(name,nullptr);
    std::string file(p),entry(n);e->ReleaseStringUTFChars(path,p);e->ReleaseStringUTFChars(name,n);
    try{bwgame::data_loading::mpq_file<> archive(file.c_str());bwgame::a_vector<uint8_t> result;archive(result,entry.c_str());
        if(result.size()>64*1024*1024)throw std::runtime_error("Oversized test resource");
        auto out=e->NewByteArray((jsize)result.size());e->SetByteArrayRegion(out,0,(jsize)result.size(),(const jbyte*)result.data());return out;
    }catch(const std::exception& ex){e->ThrowNew(e->FindClass("java/io/IOException"),ex.what());return nullptr;}
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_org_openbw_androidtest_NativeBridge_mapScenario(JNIEnv*e,jclass,jstring p){jstring n=e->NewStringUTF("staredit\\scenario.chk");auto out=read149(e,p,n);e->DeleteLocalRef(n);return out;}
extern "C" JNIEXPORT jbyteArray JNICALL Java_org_openbw_androidtest_LocaleImport149Test_asset(JNIEnv*e,jclass,jstring p,jstring n){return read149(e,p,n);}
