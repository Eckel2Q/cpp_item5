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
#include <QFile>
#include <QTextStream>
#include <cmath>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

// Helper function to load the CSS file
QString loadStyleSheet() {
    QFile file("gameStyle.css");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        return stream.readAll();
    }
    return "";
}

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

    // Default window positions (can be reset)
    void resetState() {
        gold = 0;
        goldPerSecond = 1;
        goldValue = 1;
        platinumSpawnRate = 60;
        autoCollectRate = 10;
        platinumUnlocked = false;
        shopDiscount = 0;
        fasterGoldGenCount = 0;
        betterGoldCount = 0;
        platinumSpawnsCount = 0;
        autoGoldCollectorCount = 0;
        shopDiscountsCount = 0;
        fasterGoldGenCost = 20;
        betterGoldCost = 50;
        platinumSpawnsCost = 200;
        autoGoldCollectorCost = 500;
        shopDiscountsCost = 1000;
        emit goldChanged(gold);
        emit itemPurchased();
    }

signals:
    void goldChanged(int gold);
    void itemPurchased();
    void gameWon();
    void resetGame(); // Signal to notify windows to update UI after reset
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

        if (pixmap().isNull()) {
            QPixmap coinPixmap(isPlatinum ? 40 : 30, isPlatinum ? 40 : 30);
            coinPixmap.fill(isPlatinum ? Qt::lightGray : Qt::yellow);
            setPixmap(coinPixmap);
        }
    }

    bool isPlatinum;
};

// Base class for game windows to handle common functionality like moving and scaling
class GameWindowBase : public QWidget {
    Q_OBJECT
public:
    GameWindowBase(QWidget* parent = nullptr) : QWidget(parent) {
        setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint | Qt::FramelessWindowHint);
        setProperty("class", "GameWindowBase");

        // Setup move button
        moveButton = new QPushButton(this);
        moveButton->setIcon(QIcon("icons/ico_move.png"));
        moveButton->setFixedSize(24, 24);
        moveButton->setObjectName("moveButton");
        moveButton->move(2, 2); // Top left corner
        moveButton->setCursor(Qt::SizeAllCursor);
        moveButton->installEventFilter(this);
        
        // Ensure button is on top
        moveButton->raise();
    }

    static void setScreenGeometry(const QRect& rect) {
        screenGeometry = rect;
    }

    static QRect getScreenGeometry() {
        return screenGeometry;
    }

    virtual void setBaseSize(int w, int h) {
        baseWidth = w;
        baseHeight = h;
        setFixedSize(w * currentScale, h * currentScale);
    }

    // Call this to update scale of the window
    virtual void updateScale(float scale) {
        currentScale = scale;
        if (baseWidth > 0 && baseHeight > 0) {
            setFixedSize(baseWidth * currentScale, baseHeight * currentScale);
        }
        // Reposition move button if needed or scale its icon size?
        // For now keep move button fixed size
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (watched == moveButton) {
            if (event->type() == QEvent::MouseButtonPress) {
                QMouseEvent* me = static_cast<QMouseEvent*>(event);
                if (me->button() == Qt::LeftButton) {
                    isDragging = true;
                    dragPosition = me->globalPos() - frameGeometry().topLeft();
                    return true;
                }
            } else if (event->type() == QEvent::MouseMove) {
                QMouseEvent* me = static_cast<QMouseEvent*>(event);
                if (isDragging && (me->buttons() & Qt::LeftButton)) {
                    QPoint newPos = me->globalPos() - dragPosition;
                    
                    // Clamp to selected screen
                    if (!screenGeometry.isNull()) {
                        if (newPos.x() < screenGeometry.left()) newPos.setX(screenGeometry.left());
                        if (newPos.y() < screenGeometry.top()) newPos.setY(screenGeometry.top());
                        if (newPos.x() + width() > screenGeometry.right()) newPos.setX(screenGeometry.right() - width());
                        if (newPos.y() + height() > screenGeometry.bottom()) newPos.setY(screenGeometry.bottom() - height());
                    }
                    
                    move(newPos);
                    return true;
                }
            } else if (event->type() == QEvent::MouseButtonRelease) {
                isDragging = false;
                return true;
            }
        }
        return QWidget::eventFilter(watched, event);
    }
    
    // Allow subclasses to resize event to keep move button in place
    void resizeEvent(QResizeEvent* event) override {
        QWidget::resizeEvent(event);
        if (moveButton) {
            moveButton->move(2, 2);
            moveButton->raise();
        }
    }

    int baseWidth = 0;
    int baseHeight = 0;
    float currentScale = 1.0f;

private:
    QPushButton* moveButton;
    bool isDragging = false;
    QPoint dragPosition;
    static QRect screenGeometry;
};

QRect GameWindowBase::screenGeometry;

class GameWindow : public GameWindowBase {
    Q_OBJECT
public:
    GameWindow(GameState* state) : GameWindowBase(nullptr), gameState(state) {
        setWindowTitle("Gold Clicker Game");
        setBaseSize(600, 400);

        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(10, 30, 10, 10); // Top margin for move button space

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
        connect(gameState, &GameState::resetGame, this, &GameWindow::handleReset);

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
    
    void updateScale(float scale) override {
        GameWindowBase::updateScale(scale);
        // Resize scene logic could be added here if needed
    }

protected:
    void mousePressEvent(QMouseEvent* event) override {
        QPointF pos = view->mapToScene(view->mapFromGlobal(event->globalPos())); // Fix coordinate mapping
        // Simply mapping using view->mapToScene(event->pos() - view->pos()) is risky if layouts change
        // Better:
        QPoint viewPos = view->mapFrom(this, event->pos());
        QPointF scenePos = view->mapToScene(viewPos);
        
        QGraphicsItem* item = scene->itemAt(scenePos, QTransform());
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

    void handleReset() {
        updateGoldDisplay(0);
        // Clear scene
        scene->clear();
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

// Start Screen Class
class StartScreen : public QWidget {
    Q_OBJECT
public:
    StartScreen(QWidget* parent = nullptr) : QWidget(parent) {
        setWindowTitle("Start Game");
        setFixedSize(400, 300);
        // Use regular window frame for start screen or custom? 
        // "Add a start screen... this essentially replaces the displayoptions window"
        // Let's keep it simple with standard frame or custom if consistent.
        // User didn't specify frameless for start screen, but consistent look is good.
        
        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setSpacing(20);
        layout->setAlignment(Qt::AlignCenter);

        QLabel* titleLabel = new QLabel("Makron's Clicker Game");
        titleLabel->setStyleSheet("font-size: 24px; font-weight: bold; color: black;");
        titleLabel->setAlignment(Qt::AlignCenter);
        layout->addWidget(titleLabel);

        // Monitor selection
        QLabel* monitorLabel = new QLabel("Select Display:");
        monitorLabel->setAlignment(Qt::AlignCenter);
        layout->addWidget(monitorLabel);

        monitorComboBox = new QComboBox();
        QList<QScreen*> screens = QGuiApplication::screens();
        for (int i = 0; i < screens.size(); ++i) {
            QScreen* screen = screens[i];
            QString displayName = "Display " + QString::number(i+1) + " (" +
                                 QString::number(screen->geometry().width()) + "x" +
                                 QString::number(screen->geometry().height()) + ")";
            monitorComboBox->addItem(displayName, i);
        }
        layout->addWidget(monitorComboBox);

        QPushButton* playButton = new QPushButton("Play");
        playButton->setFixedSize(200, 40);
        connect(playButton, &QPushButton::clicked, this, &StartScreen::onPlayClicked);
        layout->addWidget(playButton);

        QPushButton* creditsButton = new QPushButton("Credits");
        creditsButton->setFixedSize(200, 40);
        connect(creditsButton, &QPushButton::clicked, this, [](){ QMessageBox::information(nullptr, "Credits", "Created by Makron."); });
        layout->addWidget(creditsButton);

        QPushButton* quitButton = new QPushButton("Quit Game");
        quitButton->setFixedSize(200, 40);
        connect(quitButton, &QPushButton::clicked, qApp, &QApplication::quit);
        layout->addWidget(quitButton);
    }

    int getSelectedMonitorIndex() const {
        return monitorComboBox->currentData().toInt();
    }

signals:
    void gameStart();

private slots:
    void onPlayClicked() {
        emit gameStart();
        close();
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

class SettingsWindow : public GameWindowBase {
    Q_OBJECT
public:
    SettingsWindow(GameState* state, std::function<void()> resetPosCallback) 
        : GameWindowBase(nullptr), gameState(state), resetPositions(resetPosCallback) {
        setWindowTitle("Settings");
        setBaseSize(250, 300); // Increased size for new options

        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(10, 30, 10, 10);
        layout->setSpacing(10);

        QLabel* titleLabel = new QLabel("Game Settings");
        titleLabel->setAlignment(Qt::AlignCenter);
        titleLabel->setStyleSheet("font-weight: bold;");
        layout->addWidget(titleLabel);

        // Font Size Adjustment
        QLabel* fontLabel = new QLabel("Font Size Scale:");
        layout->addWidget(fontLabel);
        
        QSpinBox* fontScaleBox = new QSpinBox();
        fontScaleBox->setRange(80, 150);
        fontScaleBox->setValue(100);
        fontScaleBox->setSuffix("%");
        connect(fontScaleBox, QOverload<int>::of(&QSpinBox::valueChanged), this, &SettingsWindow::updateFontSize);
        layout->addWidget(fontScaleBox);

        // Reset Positions
        QPushButton* resetPosButton = new QPushButton("Reset Window Positions");
        connect(resetPosButton, &QPushButton::clicked, this, resetPositions);
        layout->addWidget(resetPosButton);

        // Reset Game
        QPushButton* resetGameButton = new QPushButton("Reset Game Stats");
        connect(resetGameButton, &QPushButton::clicked, this, [this]() {
            QMessageBox::StandardButton reply;
            reply = QMessageBox::question(this, "Reset Game", "Are you sure you want to reset all progress?",
                                          QMessageBox::Yes|QMessageBox::No);
            if (reply == QMessageBox::Yes) {
                this->gameState->resetState();
            }
        });
        layout->addWidget(resetGameButton);

        QPushButton* closeGameButton = new QPushButton("Exit Game");
        connect(closeGameButton, &QPushButton::clicked, qApp, &QApplication::quit);
        layout->addWidget(closeGameButton);
    }

private slots:
    void updateFontSize(int value) {
        float scale = value / 100.0f;
        
        // Update stylesheet font size
        QString style = loadStyleSheet();
        style += QString("\nQWidget { font-size: %1px; }").arg(static_cast<int>(12 * scale));
        qApp->setStyleSheet(style);
        
        // Notify all windows to scale (rudimentary implementation via static or global, 
        // ideally should use signal/slot but windows are created in main)
        // We can emit a signal if we had a central controller, 
        // or just rely on the user manually handling layout or implementing a global event.
        // For this task, let's assume we need to trigger the scale update.
        // We can store a list of windows in main or use QApplication::topLevelWidgets.
        
        for (QWidget* widget : QApplication::topLevelWidgets()) {
            GameWindowBase* gameWin = qobject_cast<GameWindowBase*>(widget);
            if (gameWin) {
                gameWin->updateScale(scale);
            }
        }
    }

private:
    GameState* gameState;
    std::function<void()> resetPositions;
};

class ShopWindow : public GameWindowBase {
    Q_OBJECT
public:
    ShopWindow(GameState* state) : GameWindowBase(nullptr), gameState(state) {
        setWindowTitle("Shop");
        setBaseSize(500, 1200);

        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(10, 30, 10, 10);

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
        connect(gameState, &GameState::resetGame, this, &ShopWindow::updateShopItems);
    }

private slots:
    void updateGoldDisplay(int gold) {
        goldLabel->setText("Gold: " + QString::number(gold));
    }

    void updateShopItems() {
        // Need to rebuild or update?
        // The original code pushed back to a vector. We should update the labels.
        // But the original code was: 
        // void updateItemDisplay(ShopItemWidgets& item) { ... checks title ... }
        // So we just iterate and update.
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

class InventoryWindow : public GameWindowBase {
    Q_OBJECT
public:
    InventoryWindow(GameState* state) : GameWindowBase(nullptr), gameState(state) {
        setWindowTitle("Inventory");
        setBaseSize(300, 200);

        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(10, 30, 10, 10);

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
    
    // Load CSS
    app.setStyleSheet(loadStyleSheet());

#ifdef _WIN32
    hideTaskbar();

    QObject::connect(&app, &QCoreApplication::aboutToQuit, []() {
        showTaskbar();
    });
#endif

    // Show start screen
    StartScreen startScreen;
    // Apply style to start screen too? Yes, via app stylesheet.
    startScreen.show();
    
    // Event loop for start screen
    QEventLoop loop;
    QObject::connect(&startScreen, &StartScreen::gameStart, &loop, &QEventLoop::quit);
    QObject::connect(&app, &QApplication::lastWindowClosed, &loop, &QEventLoop::quit);
    
    // If we closed the start screen without clicking play (e.g. quit button), we should exit
    // However, the quit button calls qApp->quit(), which closes all windows.
    // The loop needs to wait.
    
    // Better approach: use QDialog::exec() semantic or similar blocking.
    // Since StartScreen is a QWidget, we can use a loop.
    // If app quits, loop quits.
    
    // But wait, if we click "Play", we want to continue.
    // Let's hide startScreen when play is clicked and then break loop.
    
    bool gameStarted = false;
    QObject::connect(&startScreen, &StartScreen::gameStart, [&](){
        gameStarted = true;
    });
    
    // We need to wait for user interaction
    // Simplest way for this flow:
    // StartScreen as a modal-like window?
    // Or just run app.exec() with StartScreen, and when Play is clicked, show other windows?
    // But we need to configure monitor first.
    
    // Let's use a local event loop for the start screen
    loop.exec();
    
    if (!gameStarted) {
        return 0;
    }

    // Get the selected monitor
    int selectedMonitorIndex = startScreen.getSelectedMonitorIndex();
    QList<QScreen*> screens = QGuiApplication::screens();
    if (selectedMonitorIndex >= screens.size()) {
        selectedMonitorIndex = 0; // Fallback to primary screen
    }
    QScreen* selectedScreen = screens[selectedMonitorIndex];
    
    // Set global screen geometry for clamping
    GameWindowBase::setScreenGeometry(selectedScreen->geometry());

    // Create background window
    BackgroundWindow backgroundWindow(selectedScreen);
    backgroundWindow.show();

    // Create game state
    GameState gameState;

    // Create game windows
    GameWindow gameWindow(&gameState);
    ShopWindow shopWindow(&gameState);
    InventoryWindow inventoryWindow(&gameState);
    
    // Setup reset positions callback
    auto resetPositions = [&]() {
        QRect screenGeometry = selectedScreen->geometry();
        int centerX = screenGeometry.x() + screenGeometry.width() / 2;
        int centerY = screenGeometry.y() + screenGeometry.height() / 2;

        gameWindow.move(centerX - 650, centerY - 200);
        shopWindow.move(centerX - 30, centerY - 700);
        inventoryWindow.move(centerX + 500, centerY - 100);
        // settingsWindow position needs to be handled if we pass it, 
        // but SettingsWindow is created after. 
        // We can pass `this` to settings window if it was one of them, but it's the one calling.
        // So SettingsWindow will reset itself and others.
        // We need reference to settingsWindow inside the callback? 
        // Circular dependency.
        // We can capture pointers if we create them first.
    };
    
    SettingsWindow settingsWindow(&gameState, [&]() {
        resetPositions();
        // Also reset settings window itself
        QRect screenGeometry = selectedScreen->geometry();
        int centerX = screenGeometry.x() + screenGeometry.width() / 2;
        int centerY = screenGeometry.y() + screenGeometry.height() / 2;
        // Need to capture settingsWindow pointer, but it's not created yet.
        // Use a pointer to pointer or lambda with capture of a pointer that is set later.
        // Or just find it via topLevelWidgets.
        
        // Simpler: Just calculate its position.
        QWidget* settings = QApplication::activeWindow(); // Likely the settings window since we clicked button
        if (settings) settings->move(centerX + 500, centerY + 150);
    });

    // Apply Windows 98 style to all windows - handled by app.setStyleSheet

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
        // winScreen->setStyleSheet(WIN98_STYLE); // Handled globally
        winScreen->show();
    });

    return app.exec();
}

#include "main.moc"
