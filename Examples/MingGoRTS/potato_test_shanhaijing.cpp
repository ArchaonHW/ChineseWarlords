#include "Campaign/Narrative/Shanhai.h"

#include <cstdio>
#include <string>

#ifndef POTATO_SHANHAI_DIR
#define POTATO_SHANHAI_DIR "assets/shanhaijing"
#endif

using Potato::Campaign::ShanhaiLibrary;

namespace {
int failures = 0;

void Check(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}
}

int main() {
    ShanhaiLibrary library;
    const auto loaded = ShanhaiLibrary::Load(POTATO_SHANHAI_DIR,
                                             library);
    Check(loaded.ok, "load versioned Shan Hai Jing content");
    Check(loaded.rejected.empty(), "all shipped entries validate");
    Check(library.Size() == 15, "fifteen entries are registered");

    const auto* fox = library.Find("jiuweihu");
    Check(fox && fox->name == "九尾狐" &&
              fox->source == "山海經·南山經·青丘之山" &&
              fox->excerpt.find("九尾") != std::string::npos,
          "register the Qingqiu nine-tailed fox with its source");

    const auto* jingwei = library.Find("jingwei");
    Check(jingwei && jingwei->section == "北山經" &&
              jingwei->description.find("東海") != std::string::npos,
          "register Jingwei from the Northern Mountains chapter");

    const auto* xingtian = library.Find("xingtian");
    Check(xingtian && xingtian->source == "山海經·海外西經·常羊之山" &&
              xingtian->excerpt.find("干戚") != std::string::npos,
          "register Xingtian with the Overseas Western chapter citation");

    const auto* dijiang = library.Find("dijiang");
    Check(dijiang && dijiang->source == "山海經·西山經·天山" &&
              dijiang->description.find("六足四翼") != std::string::npos,
          "register the Dijiang record from the Western Mountains chapter");

    const auto* taotie = library.Find("taotie");
    Check(taotie && taotie->name == "饕餮" &&
              taotie->source == "山海經·北山經·鉤吾之山",
          "register Taotie (Paoxiao) from the Northern Mountains chapter");

    const auto* qiongqi = library.Find("qiongqi");
    Check(qiongqi && qiongqi->section == "西山經" &&
              qiongqi->excerpt.find("窮奇") != std::string::npos,
          "register Qiongqi from the Western Mountains chapter");

    const auto* taowu = library.Find("taowu");
    Check(taowu && taowu->source == "神異經·西荒經",
          "register Taowu with its Shenyijing citation");

    const auto* fenghuang = library.Find("fenghuang");
    Check(fenghuang && fenghuang->source == "山海經·南山經·丹穴之山",
          "register Fenghuang from the Southern Mountains chapter");

    const auto* yinglong = library.Find("yinglong");
    Check(yinglong && yinglong->section == "大荒東經",
          "register Yinglong from the Great Wilderness Eastern chapter");

    const auto* qilin = library.Find("qilin");
    Check(qilin && qilin->source == "詩經·周南·麟之趾",
          "register Qilin with its Shijing citation");

    const auto* baize = library.Find("baize");
    Check(baize && baize->source == "軒轅本紀",
          "register Baize with its Xuanyuan Benji citation");

    const auto* kuafu = library.Find("kuafu");
    Check(kuafu && kuafu->name == "夸父" &&
              kuafu->source == "山海經·海外北經",
          "register Kuafu from the Overseas Northern chapter");

    const auto* zhulong = library.Find("zhulong");
    Check(zhulong && zhulong->section == "大荒北經" &&
              zhulong->excerpt.find("其視乃明") != std::string::npos,
          "register Zhulong from the Great Wilderness Northern chapter");

    const auto* xiwangmu = library.Find("xiwangmu");
    Check(xiwangmu && xiwangmu->source == "山海經·西山經·玉山",
          "register Xiwangmu from the Western Mountains chapter");

    const auto* nuwa = library.Find("nuwa");
    Check(nuwa && nuwa->source == "淮南子·覽冥訓",
          "register Nuwa with its Huainanzi citation");

    bool complete = true;
    for (const auto& entry : library.Entries()) {
        complete = complete && !entry.id.empty() &&
                   !entry.section.empty() && !entry.name.empty() &&
                   !entry.description.empty() && !entry.excerpt.empty() &&
                   !entry.source.empty();
    }
    Check(complete, "every entry has a description and source");

    if (failures == 0) {
        std::puts("All Shan Hai Jing content checks passed.");
        return 0;
    }
    std::fprintf(stderr, "%d check(s) failed.\n", failures);
    return 1;
}
