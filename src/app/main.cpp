#include "ui/MainWindow.h"
#include "ui/Theme.h"

#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("FireworksShop"));
    QApplication::setOrganizationDomain(QStringLiteral("fireworksshop.local"));
    QApplication::setApplicationName(QStringLiteral("FireworksShopDemo"));
    QApplication::setApplicationDisplayName(QStringLiteral("分拣小店 · 烟花铺"));
    QApplication::setApplicationVersion(QStringLiteral("1.0.0"));

    app.setFont(ui::bodyFont(14));
    app.setStyleSheet(ui::applicationStyleSheet());

    ui::MainWindow window;
    window.show();
    return app.exec();
}
