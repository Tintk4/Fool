// newsworker.cpp
#include "newsworker.h"
#include <QDebug>

NewsWorker::NewsWorker(QObject *parent)
    : QObject(parent)
{
    timer = new QTimer(this);
    timer->setInterval(15000); // 默认60秒
    connect(timer, &QTimer::timeout, this, &NewsWorker::processNews);


    // 添加示例新闻
    addNews("贝克兰德技术大学今日开学");
    addNews("局势升级！弗萨克帝国在边境增加驻军");
    addNews("极光会宣布对东区袭击事件负责");
    addNews("机械之心小队成功解救被困富豪");
    addNews("廷根市重建工作正在进行");
    addNews("营收压力加大，贝克兰德铁路股份有限公司出售15%股份");
    addNews("皇后区发生一起针对玫瑰学派的袭击事件");
    addNews("当心！因蒂斯间谍可能潜伏在你的身边");
    addNews("格尔曼斯帕罗再次出现！地狱上将被击杀！");
    addNews("班西港封锁即将解禁");
    addNews("东拜朗再次发生活祭事件，血腥恐怖");
    addNews("伦堡再次下令鼓励招收外国留学生");
    addNews("费内波特今日进入秋收季节，大地母神教会宣布加强保护");
    addNews("因蒂斯大使馆遇袭！匿名组织宣称对此负责");
    addNews("鲁恩军方深夜行动：破获跨邦走私网，缴获封印物27件");
    addNews("塞加尔边境冲突升级！两国宣布进入战时状态");
    addNews("战神教会突袭玫瑰学派据点，查获活祭证据");
    addNews("蒸汽列车脱轨事故！贝克兰德至廷根线路中断");
    addNews("弗萨克帝国宣布扩军：征兵令今日生效，适龄青年需报到");
    addNews("永恒烈阳教会谴责：西维拉斯省发生亵渎圣像事件");
    addNews("海上风暴袭击普利兹港！多艘货船失踪，救援队已出动");
    addNews("皇后区房价暴跌30%！居民恐慌性抛售房产");
    addNews("贝克兰德大学新规：神秘学纳入必修课引争议");
    addNews("廷根市孤儿院丑闻：多名儿童疑似被用于隐秘实验");
    addNews("弗萨克帝国粮食危机！面包价格单日暴涨200%");
    addNews("大地母神教会义诊：免费发放'生命药剂'引万人排队");
    addNews("鲁恩王室颁布《禁酒令》：酒吧业者抗议示威");
    addNews("东区贫民窟爆发瘟疫！值夜者小队紧急封锁街区");
    addNews("极光会再发预言：月蚀之夜将现'血月之门'");
    addNews("密修会成员叛逃！携带《安提戈努斯手稿》失踪");
    addNews("生命学派遭渗透？高层会议爆发非凡能力冲突");
    addNews("星象异常：天文台检测到群星轨迹集体偏移");
    addNews("愚者教堂惊现神迹！石像流泪引信徒朝圣");
    addNews("心理炼金会警告：梦境网络遭未知精神污染");
    addNews("格尔曼·斯帕罗踪迹再现！疑似现身加尔加斯群岛");
    addNews("封印物0-13失控！机械之心启动最高应急预案");
    addNews("因蒂斯财团收购廷根钢厂，千名工人面临裁员");
    addNews("贝克兰德证券交易所熔断！金融大鳄疑操纵市场");
    addNews("费内波特粮仓火灾！秋收储备损失超20%");
    addNews("伦堡大学专利争端：仿生机械臂技术陷侵权风波");
    addNews("苏尼亚岛海底矿脉面临枯竭！稀有金属价格飙升");
    addNews("鲁恩铁路公司拆分重组！工会发起罢工抗议");
    addNews("班西港解禁首日：走私船队借机涌入引海关激战");
}

void NewsWorker::start()
{
    if (!newsList.isEmpty()) {
        timer->start();
        processNews(); // 立即处理一次
    }
}

void NewsWorker::stop()
{
    timer->stop();
}


void NewsWorker::addNews(const QString &news)
{
    QMutexLocker locker(&mutex);
    newsList.append(news);
}

void NewsWorker::clearNews()
{
    QMutexLocker locker(&mutex);
    newsList.clear();
    currentIndex = 0;
}

void NewsWorker::processNews()
{
    QMutexLocker locker(&mutex);

    if (newsList.isEmpty()) {
        emit updateNews("当前无热点新闻", "请添加新闻", "NO NEWS PROVIDEE");
        return;
    }

    // 获取三条新闻
    QString news1 = newsList.at(currentIndex % newsList.size());
    currentIndex = (currentIndex + 1) % newsList.size();

    QString news2 = newsList.at(currentIndex % newsList.size());
    currentIndex = (currentIndex + 1) % newsList.size();

    QString news3 = newsList.at(currentIndex % newsList.size());
    currentIndex = (currentIndex + 1) % newsList.size();

    // 发送更新信号
    emit updateNews(news1, news2, news3);
}
