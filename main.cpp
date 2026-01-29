// All necessary directives for the game
#include <QApplication>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>
#include <QTimer>
#include <QRandomGenerator>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QMessageBox>
#include <QFont>
#include <QScrollArea>
#include <QGridLayout>
#include <QMouseEvent>
#include <QGraphicsItem>
#include <QScreen>
#include <QComboBox>
#include <QDialog>
#include <QStyleFactory>
#include <QMainWindow>
#include <QMenuBar>
#include <QAction>
#include <QGuiApplication>
#include <cmath>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

// Most of the CSS stylesheet code for the game
const QString WIN98_STYLE = "QWidget {"
                           "  background-color: #C0C0C0;"
                           "  color: white;"
                           "  font-family: 'MS Sans Serif', Arial, sans-serif;"
                           "}"
                           "QPushButton {"
                           "  background-color: #C0C0C0;"
                           "  border: 2px solid #808080;"
                           "  border-top-color: white;"
                           "  border-left-color: white;"
                           "  padding: 2px 8px;"
                           "}"
                           "QPushButton:pressed {"
                           "  border: 2px solid #808080;"
                           "  border-bottom-color: white;"
                           "  border-right-color: white;"
                           "}"
                           "QLabel {"
                           "  color: black;"
                           "}"
                           "QScrollArea, QGraphicsView {"
                           "  border: 2px solid #808080;"
                           "  border-top-color: #404040;"
                           "  border-left-color: #404040;"
                           "  background-color: #c3c3c3;"
                           "}";

// GameState initialization. Sets up the necessary variables for the game as a whole
class GameState : public QObject {
    Q_OBJECT
public:
    int gold = 0;
    int goldPerSecond = 1;
    int goldValue = 1;
    int platinumSpawnRate = 60;
    int autoCollectRate = 10;
    bool platinumUnlocked = false;
    int shopDiscount = 0;

    // Item quantities
    int fasterGoldGenCount = 0;
    int betterGoldCount = 0;
    int platinumSpawnsCount = 0;
    int autoGoldCollectorCount = 0;
    int shopDiscountsCount = 0;

    // Item costs
    int fasterGoldGenCost = 20;
    int betterGoldCost = 50;
    int platinumSpawnsCost = 200;
    int autoGoldCollectorCost = 500;
    int shopDiscountsCost = 1000;

signals:
    void goldChanged(int gold);
    void itemPurchased();
    void gameWon();
};


// GoldCoin class initialization. Sets up necessary attributes.
class GoldCoin : public QGraphicsPixmapItem {
public:
    GoldCoin(bool isPlatinum = false) : isPlatinum(isPlatinum) {
        if (isPlatinum) {
            setPixmap(QPixmap("platinum.png").scaled(40, 40));
        } else {
            setPixmap(QPixmap("gold.png").scaled(30, 30));
        }

        if (!pixmap().isNull()) {
            QPixmap coinPixmap(isPlatinum ? 40 : 30, isPlatinum ? 40 : 30);
            coinPixmap.fill(isPlatinum ? Qt::lightGray : Qt::yellow);
            setPixmap(coinPixmap);
        }
    }

    bool isPlatinum;
};

class GameWindow : public QWidget {
    Q_OBJECT
public:
    GameWindow(GameState* state) : gameState(state) {
        setWindowTitle("Gold Clicker Game");
        setFixedSize(600, 400);
        setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint | Qt::FramelessWindowHint);

        QVBoxLayout* layout = new QVBoxLayout(this);

        goldLabel = new QLabel("Gold: 0");
        goldLabel->setStyleSheet("color: black; font-family: 'MS Sans Serif';");
        layout->addWidget(goldLabel);

        scene = new QGraphicsScene(this);
        scene->setSceneRect(0, 0, 580, 350);
        scene->setBackgroundBrush(Qt::gray);

        view = new QGraphicsView(scene);
        view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        layout->addWidget(view);

        connect(gameState, &GameState::goldChanged, this, &GameWindow::updateGoldDisplay);

        goldSpawnTimer = new QTimer(this);
        connect(goldSpawnTimer, &QTimer::timeout, this, &GameWindow::spawnGold);
        goldSpawnTimer->start(1000);

        platinumSpawnTimer = new QTimer(this);
        connect(platinumSpawnTimer, &QTimer::timeout, this, &GameWindow::spawnPlatinum);
        platinumSpawnTimer->start(gameState->platinumSpawnRate * 1000);

        autoCollectTimer = new QTimer(this);
        connect(autoCollectTimer, &QTimer::timeout, this, &GameWindow::autoCollectGold);
        autoCollectTimer->start(gameState->autoCollectRate * 1000);
    }

    bool checkCoinOverlap(int x, int y, int size) {
        QRectF newCoinRect(x, y, size, size);

        for (QGraphicsItem* item : scene->items()) {
            GoldCoin* coin = dynamic_cast<GoldCoin*>(item);
            if (coin) {
                QRectF existingCoinRect = coin->sceneBoundingRect();
                if (newCoinRect.intersects(existingCoinRect)) {
                    return true; // Overlap detected
                }
            }
        }
        return false; // No overlap
    }

protected:
    void mousePressEvent(QMouseEvent* event) override {
        QPointF pos = view->mapToScene(event->pos() - view->pos());
        QGraphicsItem* item = scene->itemAt(pos, QTransform());
        if (item) {
            GoldCoin* coin = dynamic_cast<GoldCoin*>(item);
            if (coin) {
                int value = coin->isPlatinum ? 5 * gameState->goldValue : gameState->goldValue;
                gameState->gold += value;
                emit gameState->goldChanged(gameState->gold);
                scene->removeItem(coin);
                delete coin;

                if (gameState->gold >= 10000) {
                    emit gameState->gameWon();
                }
            }
        }
        QWidget::mousePressEvent(event);
    }

private slots:
    void updateGoldDisplay(int gold) {
        goldLabel->setText("Gold: " + QString::number(gold));
    }

    void spawnGold() {
        // Check if we've reached the maximum number of coins
        if (scene->items().size() >= 30) {
            return;
        }

        // Spawn half the rate of gold per second (as requested)
        int spawnCount = std::max(1, gameState->goldPerSecond / 2);

        for (int i = 0; i < spawnCount; i++) {
            // Try to find a non-overlapping position (max 10 attempts)
            bool positionFound = false;
            int x, y;

            for (int attempt = 0; attempt < 10; attempt++) {
                x = QRandomGenerator::global()->bounded(static_cast<int>(scene->width() - 30));
                y = QRandomGenerator::global()->bounded(static_cast<int>(scene->height() - 30));

                if (!checkCoinOverlap(x, y, 30)) {
                    positionFound = true;
                    break;
                }
            }

            if (positionFound) {
                GoldCoin* coin = new GoldCoin();
                coin->setPos(x, y);
                scene->addItem(coin);

                // Reduced lifetime to 5 seconds as requested
                QTimer::singleShot(5000, [this, coin]() {
                    if (scene->items().contains(coin)) {
                        scene->removeItem(coin);
                        delete coin;
                    }
                });
            }
        }
    }

    void spawnPlatinum() {
        // Check if we've reached the maximum number of coins
        if (scene->items().size() >= 30 || !gameState->platinumUnlocked) {
            return;
        }

        // Try to find a non-overlapping position (max 10 attempts)
        bool positionFound = false;
        int x, y;

        for (int attempt = 0; attempt < 10; attempt++) {
            x = QRandomGenerator::global()->bounded(static_cast<int>(scene->width() - 40));
            y = QRandomGenerator::global()->bounded(static_cast<int>(scene->height() - 40));

            if (!checkCoinOverlap(x, y, 40)) {
                positionFound = true;
                break;
            }
        }

        if (positionFound) {
            GoldCoin* platinum = new GoldCoin(true);
            platinum->setPos(x, y);
            scene->addItem(platinum);

            // Reduced lifetime to 5 seconds as requested
            QTimer::singleShot(5000, [this, platinum]() {
                if (scene->items().contains(platinum)) {
                    scene->removeItem(platinum);
                    delete platinum;
                }
            });
        }
    }

    void autoCollectGold() {
        if (gameState->autoGoldCollectorCount > 0) {
            gameState->gold += gameState->autoGoldCollectorCount;
            emit gameState->goldChanged(gameState->gold);

            if (gameState->gold >= 10000) {
                emit gameState->gameWon();
            }
        }
    }

private:
    GameState* gameState;
    QLabel* goldLabel;
    QGraphicsScene* scene;
    QGraphicsView* view;
    QTimer* goldSpawnTimer;
    QTimer* platinumSpawnTimer;
    QTimer* autoCollectTimer;
};

// New classes for the requested features
class MonitorSelectionDialog : public QDialog {
    Q_OBJECT
public:
    MonitorSelectionDialog(QWidget* parent = nullptr) : QDialog(parent) {
        setWindowTitle("Select Display");
        setFixedSize(400, 200);
        setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

        QVBoxLayout* layout = new QVBoxLayout(this);

        QLabel* titleLabel = new QLabel("Select which display to use:");
        layout->addWidget(titleLabel);

        monitorComboBox = new QComboBox();

        // Populate the combo box with available screens
        QList<QScreen*> screens = QGuiApplication::screens();
        for (int i = 0; i < screens.size(); ++i) {
            QScreen* screen = screens[i];
            QString displayName = "Display " + QString::number(i+1) + " (" +
                                 QString::number(screen->geometry().width()) + "x" +
                                 QString::number(screen->geometry().height()) + ")";
            monitorComboBox->addItem(displayName, i);
        }

        layout->addWidget(monitorComboBox);

        QPushButton* okButton = new QPushButton("OK");
        connect(okButton, &QPushButton::clicked, this, &QDialog::accept);
        layout->addWidget(okButton);

        setStyleSheet(WIN98_STYLE);
    }

    int getSelectedMonitorIndex() const {
        return monitorComboBox->currentData().toInt();
    }

private:
    QComboBox* monitorComboBox;
};

class BackgroundWindow : public QWidget {
    Q_OBJECT
public:
    BackgroundWindow(QScreen* screen) {
        setWindowFlags(Qt::Tool                // Doesn't show in taskbar
                              | Qt::FramelessWindowHint  // No title bar
                              | Qt::WindowStaysOnBottomHint  // Always stay behind
                              | Qt::BypassWindowManagerHint); // Avoid z-order changes
        setFocusPolicy(Qt::NoFocus);
        setStyleSheet("background-color: #008080;"); // Windows 98 teal background

        // Set the window to cover the entire screen
        setGeometry(screen->geometry());
    }
};

class SettingsWindow : public QWidget {
    Q_OBJECT
public:
    SettingsWindow() {
        setWindowTitle("Settings");
        setFixedSize(200, 150);
        setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint | Qt::FramelessWindowHint);

        QVBoxLayout* layout = new QVBoxLayout(this);

        QLabel* titleLabel = new QLabel("Game Settings");
        titleLabel->setAlignment(Qt::AlignCenter);
        layout->addWidget(titleLabel);

        QPushButton* closeGameButton = new QPushButton("Exit Game");
        connect(closeGameButton, &QPushButton::clicked, qApp, &QApplication::quit);
        layout->addWidget(closeGameButton);

        setStyleSheet(WIN98_STYLE);
    }
};

class ShopWindow : public QWidget {
    Q_OBJECT
public:
    ShopWindow(GameState* state) : gameState(state) {
        setWindowTitle("Shop");
        setFixedSize(500, 1200); // Expanded height to show all items
        setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint | Qt::FramelessWindowHint);

        QVBoxLayout* layout = new QVBoxLayout(this);

        QLabel* titleLabel = new QLabel("SHOP");
        titleLabel->setAlignment(Qt::AlignCenter);
        titleLabel->setStyleSheet("font-size: 15px; font-weight: bold;");
        layout->addWidget(titleLabel);

        goldLabel = new QLabel("Gold: 0");
        layout->addWidget(goldLabel);

        QScrollArea* scrollArea = new QScrollArea;
        QWidget* itemsContainer = new QWidget;
        QVBoxLayout* itemsLayout = new QVBoxLayout(itemsContainer);

        createShopItem(itemsLayout,
                      "Faster Gold Generation",
                      "Increases Gold Generation Per Second by 1",
                      gameState->fasterGoldGenCost,
                      gameState->fasterGoldGenCount,
                      [this]() { buyFasterGoldGen(); });

        createShopItem(itemsLayout,
                      "Better Gold",
                      "Increases the value of each Gold pickup by 1",
                      gameState->betterGoldCost,
                      gameState->betterGoldCount,
                      [this]() { buyBetterGold(); });

        createShopItem(itemsLayout,
                      "Platinum Spawns",
                      "Unlocks platinum coins worth 5 gold. Improves spawn rate with each purchase.",
                      gameState->platinumSpawnsCost,
                      gameState->platinumSpawnsCount,
                      [this]() { buyPlatinumSpawns(); });

        createShopItem(itemsLayout,
                      "Auto Gold Collector",
                      "Automatically collects gold. Improves rate with each purchase.",
                      gameState->autoGoldCollectorCost,
                      gameState->autoGoldCollectorCount,
                      [this]() { buyAutoGoldCollector(); });

        createShopItem(itemsLayout,
                      "Shop Discounts",
                      "Makes all other shop items 10% cheaper when purchased.",
                      gameState->shopDiscountsCost,
                      gameState->shopDiscountsCount,
                      [this]() { buyShopDiscounts(); });

        scrollArea->setWidget(itemsContainer);
        scrollArea->setWidgetResizable(true);
        layout->addWidget(scrollArea);

        connect(gameState, &GameState::goldChanged, this, &ShopWindow::updateGoldDisplay);
        connect(gameState, &GameState::itemPurchased, this, &ShopWindow::updateShopItems);
    }

private slots:
    void updateGoldDisplay(int gold) {
        goldLabel->setText("Gold: " + QString::number(gold));
    }

    void updateShopItems() {
        for (auto& item : shopItems) {
            updateItemDisplay(item);
        }
    }

    void buyFasterGoldGen() {
        if (gameState->gold >= gameState->fasterGoldGenCost) {
            gameState->gold -= gameState->fasterGoldGenCost;
            gameState->fasterGoldGenCount++;
            gameState->goldPerSecond++;

            gameState->fasterGoldGenCost = std::ceil(gameState->fasterGoldGenCost * 1.1);

            emit gameState->goldChanged(gameState->gold);
            emit gameState->itemPurchased();
        }
    }

    void buyBetterGold() {
        if (gameState->gold >= gameState->betterGoldCost) {
            gameState->gold -= gameState->betterGoldCost;
            gameState->betterGoldCount++;
            gameState->goldValue++;

            gameState->betterGoldCost = std::ceil(gameState->betterGoldCost * 1.1);

            emit gameState->goldChanged(gameState->gold);
            emit gameState->itemPurchased();
        }
    }

    void buyPlatinumSpawns() {
        if (gameState->gold >= gameState->platinumSpawnsCost) {
            gameState->gold -= gameState->platinumSpawnsCost;
            gameState->platinumSpawnsCount++;

            if (gameState->platinumSpawnsCount == 1) {
                gameState->platinumUnlocked = true;
            }

            if (gameState->platinumSpawnRate > 5) {
                gameState->platinumSpawnRate--;
            }

            gameState->platinumSpawnsCost = std::ceil(gameState->platinumSpawnsCost * 1.1);

            emit gameState->goldChanged(gameState->gold);
            emit gameState->itemPurchased();
        }
    }

    void buyAutoGoldCollector() {
        if (gameState->gold >= gameState->autoGoldCollectorCost) {
            gameState->gold -= gameState->autoGoldCollectorCost;
            gameState->autoGoldCollectorCount++;

            if (gameState->autoCollectRate > 1) {
                gameState->autoCollectRate--;
            }

            gameState->autoGoldCollectorCost = std::ceil(gameState->autoGoldCollectorCost * 1.1);

            emit gameState->goldChanged(gameState->gold);
            emit gameState->itemPurchased();
        }
    }

    void buyShopDiscounts() {
        if (gameState->gold >= gameState->shopDiscountsCost) {
            gameState->gold -= gameState->shopDiscountsCost;
            gameState->shopDiscountsCount++;
            gameState->shopDiscount += 10;

            applyDiscounts();

            gameState->shopDiscountsCost = std::ceil(gameState->shopDiscountsCost * 1.1);

            emit gameState->goldChanged(gameState->gold);
            emit gameState->itemPurchased();
        }
    }

    void applyDiscounts() {
        gameState->fasterGoldGenCost = std::ceil(gameState->fasterGoldGenCost * 0.9);
        gameState->betterGoldCost = std::ceil(gameState->betterGoldCost * 0.9);
        gameState->platinumSpawnsCost = std::ceil(gameState->platinumSpawnsCost * 0.9);
        gameState->autoGoldCollectorCost = std::ceil(gameState->autoGoldCollectorCost * 0.9);
    }

private:
    struct ShopItemWidgets {
        QLabel* titleLabel;
        QLabel* descLabel;
        QLabel* costLabel;
        QLabel* countLabel;
        QPushButton* buyButton;
        GameState* gameState;
        QLabel* goldLabel;
        std::vector<ShopItemWidgets> shopItems;
    };

    void createShopItem(QVBoxLayout* layout, const QString& title, const QString& description,
                        int cost, int count, std::function<void()> buyFunction) {
        QWidget* itemWidget = new QWidget;
        QVBoxLayout* itemLayout = new QVBoxLayout(itemWidget);

        QLabel* titleLabel = new QLabel(title);
        titleLabel->setStyleSheet("font-weight: bold; font-size: 14px;");

        QLabel* descLabel = new QLabel(description);
        descLabel->setWordWrap(true);

        QLabel* costLabel = new QLabel("Cost: " + QString::number(cost) + " Gold");
        QLabel* countLabel = new QLabel("Owned: " + QString::number(count));

        QPushButton* buyButton = new QPushButton("Buy");
        buyButton->setStyleSheet("background-color: #000000; color: #008080; border: 1px solid #008080;");
        connect(buyButton, &QPushButton::clicked, this, buyFunction);

        itemLayout->addWidget(titleLabel);
        itemLayout->addWidget(descLabel);
        itemLayout->addWidget(costLabel);
        itemLayout->addWidget(countLabel);
        itemLayout->addWidget(buyButton);

        layout->addWidget(itemWidget);
        itemWidget->setStyleSheet("border: 1px solid #008080; margin: 2px; padding: 2px;");

        ShopItemWidgets item = {titleLabel, descLabel, costLabel, countLabel, buyButton};
        shopItems.push_back(item);
    }

    void updateItemDisplay(ShopItemWidgets& item) {
        if (item.titleLabel->text() == "Faster Gold Generation") {
            item.costLabel->setText("Cost: " + QString::number(gameState->fasterGoldGenCost) + " Gold");
            item.countLabel->setText("Owned: " + QString::number(gameState->fasterGoldGenCount));
        } else if (item.titleLabel->text() == "Better Gold") {
            item.costLabel->setText("Cost: " + QString::number(gameState->betterGoldCost) + " Gold");
            item.countLabel->setText("Owned: " + QString::number(gameState->betterGoldCount));
        } else if (item.titleLabel->text() == "Platinum Spawns") {
            item.costLabel->setText("Cost: " + QString::number(gameState->platinumSpawnsCost) + " Gold");
            item.countLabel->setText("Owned: " + QString::number(gameState->platinumSpawnsCount));
        } else if (item.titleLabel->text() == "Auto Gold Collector") {
            item.costLabel->setText("Cost: " + QString::number(gameState->autoGoldCollectorCost) + " Gold");
            item.countLabel->setText("Owned: " + QString::number(gameState->autoGoldCollectorCount));
        } else if (item.titleLabel->text() == "Shop Discounts") {
            item.costLabel->setText("Cost: " + QString::number(gameState->shopDiscountsCost) + " Gold");
            item.countLabel->setText("Owned: " + QString::number(gameState->shopDiscountsCount));
        }
    }

    GameState* gameState;
    QLabel* goldLabel;
    std::vector<ShopItemWidgets> shopItems;
};

class InventoryWindow : public QWidget {
    Q_OBJECT
public:
    InventoryWindow(GameState* state) : gameState(state) {
        setWindowTitle("Inventory");
        setFixedSize(300, 200);
        setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint | Qt::FramelessWindowHint);

        QVBoxLayout* layout = new QVBoxLayout(this);

        QLabel* titleLabel = new QLabel("INVENTORY");
        titleLabel->setAlignment(Qt::AlignCenter);
        titleLabel->setStyleSheet("font-size: 20px; font-weight: bold;");
        layout->addWidget(titleLabel);

        goldLabel = new QLabel("Gold: 0");
        goldLabel->setStyleSheet("font-size: 16px;");
        layout->addWidget(goldLabel);

        progressLabel = new QLabel("Progress to Victory: 0%");
        layout->addWidget(progressLabel);

        connect(gameState, &GameState::goldChanged, this, &InventoryWindow::updateInventory);
    }

private slots:
    void updateInventory(int gold) {
        goldLabel->setText("Gold: " + QString::number(gold));

        int progress = (gold * 100) / 10000;
        progressLabel->setText("Progress to Victory: " + QString::number(progress) + "%");
    }

private:
    GameState* gameState;
    QLabel* goldLabel;
    QLabel* progressLabel;
};

class WinScreen : public QWidget {
    Q_OBJECT
public:
    WinScreen() {
        setWindowTitle("Victory!");
        setFixedSize(400, 300);

        QVBoxLayout* layout = new QVBoxLayout(this);

        QLabel* winLabel = new QLabel("YOU WON!");
        winLabel->setAlignment(Qt::AlignCenter);
        winLabel->setStyleSheet("font-size: 32px; font-weight: bold;");
        layout->addWidget(winLabel);

        QLabel* messageLabel = new QLabel("Congratulations! You've reached 10,000 gold!");
        messageLabel->setAlignment(Qt::AlignCenter);
        messageLabel->setWordWrap(true);
        layout->addWidget(messageLabel);

        QPushButton* quitButton = new QPushButton("Quit Game");
        connect(quitButton, &QPushButton::clicked, qApp, &QApplication::quit);
        layout->addWidget(quitButton);
    }
};


void hideTaskbar() {
    HWND taskbar = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (taskbar) {
        ShowWindow(taskbar, SW_HIDE);
    }
}

// Function to show the taskbar
void showTaskbar() {
    HWND taskbar = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (taskbar) {
        ShowWindow(taskbar, SW_SHOW);
    }
}


int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Set application style to Windows style for Windows 98 look
    app.setStyle(QStyleFactory::create("Windows"));

#ifdef _WIN32
    hideTaskbar();

    QObject::connect(&app, &QCoreApplication::aboutToQuit, []() {
        showTaskbar();
    });
#endif

    // Show monitor selection dialog
    MonitorSelectionDialog monitorDialog;
    if (monitorDialog.exec() != QDialog::Accepted) {
        return 0; // User canceled
    }

    // Get the selected monitor
    int selectedMonitorIndex = monitorDialog.getSelectedMonitorIndex();
    QList<QScreen*> screens = QGuiApplication::screens();
    if (selectedMonitorIndex >= screens.size()) {
        selectedMonitorIndex = 0; // Fallback to primary screen
    }
    QScreen* selectedScreen = screens[selectedMonitorIndex];

    // Create background window
    BackgroundWindow backgroundWindow(selectedScreen);
    backgroundWindow.show();

    // Create game state
    GameState gameState;

    // Create game windows
    GameWindow gameWindow(&gameState);
    ShopWindow shopWindow(&gameState);
    InventoryWindow inventoryWindow(&gameState);
    SettingsWindow settingsWindow;

    // Apply Windows 98 style to all windows
    gameWindow.setStyleSheet(WIN98_STYLE);
    shopWindow.setStyleSheet(WIN98_STYLE);
    inventoryWindow.setStyleSheet(WIN98_STYLE);
    settingsWindow.setStyleSheet(WIN98_STYLE);

    // Position windows side by side
    QRect screenGeometry = selectedScreen->geometry();
    int centerX = screenGeometry.x() + screenGeometry.width() / 2;
    int centerY = screenGeometry.y() + screenGeometry.height() / 2;

    gameWindow.move(centerX - 650, centerY - 200);
    shopWindow.move(centerX - 30, centerY - 700);
    inventoryWindow.move(centerX + 500, centerY - 100);
    settingsWindow.move(centerX + 500, centerY + 150);

    // Show all windows
    gameWindow.show();
    shopWindow.show();
    inventoryWindow.show();
    settingsWindow.show();

    QObject::connect(&gameState, &GameState::gameWon, [&]() {
        gameWindow.hide();
        shopWindow.hide();
        inventoryWindow.hide();
        settingsWindow.hide();

        WinScreen* winScreen = new WinScreen();
        winScreen->setStyleSheet(WIN98_STYLE);
        winScreen->show();
    });

    return app.exec();
}

#include "main.moc"

