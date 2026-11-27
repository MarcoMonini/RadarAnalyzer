#include "channelview.h"
#include "ui_channelview.h"

ChannelView::ChannelView(Channel *ch, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ChannelView)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);

    channel = ch;

    if(channel != nullptr){
        ChartView *view1 = channel->bw3View();
        ui->layout1->addWidget(view1);
        chartView1 = view1;

        ChartView *view2 = channel->snView();
        ui->layout2->addWidget(view2);
        chartView2 = view2;
    }


}

ChannelView::~ChannelView()
{
    delete chartView1;
    delete chartView2;
    delete ui;
}
