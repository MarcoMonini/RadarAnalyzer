#ifndef CHANNELVIEW_H
#define CHANNELVIEW_H

#include "channel.h"
#include "ilafile.h"
#include <QWidget>

namespace Ui {
class ChannelView;
}

class ChannelView : public QWidget
{
    Q_OBJECT

public:
    explicit ChannelView(Channel *ch, QWidget *parent = nullptr);
    ~ChannelView();

private:
    Ui::ChannelView *ui;
    Channel *channel;
    ChartView* chartView1;
    ChartView* chartView2;

};

#endif // CHANNELVIEW_H
