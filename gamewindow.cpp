#include "gamewindow.h"
#include <QPainter>
#include <QBrush>
#include <QPen>
#include <QColor>
#include <cstdlib>
#include <ctime>
#include <cmath>

// 构造函数：初始化游戏窗口和游戏对象
GameWindow::GameWindow(QWidget* parent) : QWidget(parent), boss(nullptr), score(0), gameOver(false), bossActive(false), 
    enemySpawnTimer(0), bossSpawnScore(250),
    leftPressed(false), rightPressed(false), upPressed(false), downPressed(false),
    currentEnemySpeed(ENEMY_SPEED), lastSpeedIncreaseScore(0),
    currentWeapon(NORMAL), weaponTimer(0) {
    
    player = new Player(WIDTH / 2 - 25, HEIGHT - 80);  // 创建玩家，位于屏幕底部中央
    
    srand(time(nullptr));  // 初始化随机数种子
    
    setFixedSize(WIDTH, HEIGHT);  // 设置窗口固定大小
    setWindowTitle("飞机大战 - Qt版");  // 设置窗口标题
    
    setFocusPolicy(Qt::StrongFocus);  // 设置焦点策略，确保能接收键盘事件
    
    gameTimer = new QTimer(this);  // 创建游戏主循环定时器
    connect(gameTimer, &QTimer::timeout, this, &GameWindow::gameLoop);
    gameTimer->start(30);  // 每30ms触发一次(约30FPS)
}

// 析构函数：释放所有动态分配的内存
GameWindow::~GameWindow() {
    delete player;
    for (auto enemy : enemies) delete enemy;
    for (auto bullet : bullets) delete bullet;
    for (auto drop : drops) delete drop;
    delete boss;
}

// 绘制事件：负责所有游戏画面的绘制
void GameWindow::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);  // 启用抗锯齿
    
    painter.fillRect(0, 0, WIDTH, HEIGHT, QColor(20, 20, 40));  // 绘制深紫色背景
    
    if (gameOver) {
        drawGameOver(painter);  // 游戏结束画面
    } else {
        drawPlayer(painter);    // 绘制玩家
        drawEnemies(painter);   // 绘制敌机
        drawBoss(painter);      // 绘制BOSS
        drawBullets(painter);   // 绘制子弹
        drawDrops(painter);     // 绘制掉落道具
        drawScore(painter);     // 绘制分数和状态信息
    }
}

// 键盘按下事件处理
void GameWindow::keyPressEvent(QKeyEvent* event) {
    if (gameOver) {
        // 游戏结束时按R键重新开始
        if (event->key() == Qt::Key_R) {
            // 清理所有对象
            delete player;
            for (auto enemy : enemies) delete enemy;
            for (auto bullet : bullets) delete bullet;
            for (auto drop : drops) delete drop;
            delete boss;
            enemies.clear();
            bullets.clear();
            drops.clear();
            
            // 重新初始化游戏状态
            player = new Player(WIDTH / 2 - 25, HEIGHT - 80);
            score = 0;
            gameOver = false;
            bossActive = false;
            enemySpawnTimer = 0;
            bossSpawnScore = 250;
            currentEnemySpeed = ENEMY_SPEED;
            lastSpeedIncreaseScore = 0;
            currentWeapon = NORMAL;
            weaponTimer = 0;
            boss = nullptr;
        }
        return;
    }
    
    // 设置按键状态
    switch (event->key()) {
        case Qt::Key_A:
        case Qt::Key_Left:
            leftPressed = true;
            break;
        case Qt::Key_D:
        case Qt::Key_Right:
            rightPressed = true;
            break;
        case Qt::Key_W:
        case Qt::Key_Up:
            upPressed = true;
            break;
        case Qt::Key_S:
        case Qt::Key_Down:
            downPressed = true;
            break;
        case Qt::Key_Space:
            shoot();  // 发射子弹
            break;
        case Qt::Key_Q:
            close();  // 退出游戏
            break;
    }
}

// 键盘释放事件处理
void GameWindow::keyReleaseEvent(QKeyEvent* event) {
    // 清除按键状态
    switch (event->key()) {
        case Qt::Key_A:
        case Qt::Key_Left:
            leftPressed = false;
            break;
        case Qt::Key_D:
        case Qt::Key_Right:
            rightPressed = false;
            break;
        case Qt::Key_W:
        case Qt::Key_Up:
            upPressed = false;
            break;
        case Qt::Key_S:
        case Qt::Key_Down:
            downPressed = false;
            break;
    }
}

// 游戏主循环：每帧执行一次
void GameWindow::gameLoop() {
    if (!gameOver) {
        // 根据按键状态移动玩家
        if (leftPressed) player->moveLeft();
        if (rightPressed) player->moveRight();
        if (upPressed) player->moveUp();
        if (downPressed) player->moveDown();
        
        // 处理武器持续时间
        if (weaponTimer > 0) {
            weaponTimer--;
            if (weaponTimer == 0) {
                currentWeapon = NORMAL;  // 武器效果结束，恢复普通武器
            }
        }
        
        update();          // 更新游戏状态
        checkCollisions(); // 碰撞检测
        repaint();         // 重绘画面
    }
}

// 生成普通敌机：随机位置从屏幕顶部生成
void GameWindow::spawnEnemy() {
    int x = rand() % (WIDTH - 100) + 10;  // 随机X坐标
    enemies.push_back(new Enemy(x, -50, currentEnemySpeed));
}

// 生成BOSS：当达到指定分数时生成
void GameWindow::spawnBoss() {
    if (!bossActive && score >= bossSpawnScore) {
        boss = new Boss(WIDTH / 2 - 40, -80);  // 在屏幕顶部中央生成BOSS
        bossActive = true;
        bossSpawnScore += 250;  // 下一个BOSS需要再获得250分
    }
}

// 生成普通掉落道具（有概率）
void GameWindow::spawnDrop(int x, int y) {
    int chance = rand() % 100;
    if (chance < DROP_CHANCE) {
        drops.push_back(new DropItem(x, y, HEALTH_DROP));         // 20%概率掉落生命
    } else if (chance < DROP_CHANCE + 10) {
        drops.push_back(new DropItem(x, y, SPECIAL_WEAPON_DROP)); // 10%概率掉落武器
    }
}

// 生成BOSS掉落道具（必定掉落）
void GameWindow::spawnBossDrop(int x, int y) {
    drops.push_back(new DropItem(x, y, HEALTH_DROP));         // 生命道具
    drops.push_back(new DropItem(x - 20, y, HEALTH_DROP));    // 生命道具
    drops.push_back(new DropItem(x + 20, y, SPECIAL_WEAPON_DROP)); // 武器道具
}

// 发射子弹：根据当前武器类型发射不同数量的子弹
void GameWindow::shoot() {
    int playerX = player->getPos().x;
    int playerY = player->getPos().y;
    
    switch (currentWeapon) {
        case NORMAL:
            bullets.push_back(new Bullet(playerX + 20, playerY - 10, PLAYER_BULLET, NORMAL));
            break;
        case DOUBLE_SHOT:
            bullets.push_back(new Bullet(playerX + 5, playerY - 10, PLAYER_BULLET, NORMAL));
            bullets.push_back(new Bullet(playerX + 35, playerY - 10, PLAYER_BULLET, NORMAL));
            break;
        case TRIPLE_SHOT:
            bullets.push_back(new Bullet(playerX, playerY - 10, PLAYER_BULLET, NORMAL));
            bullets.push_back(new Bullet(playerX + 20, playerY - 10, PLAYER_BULLET, NORMAL));
            bullets.push_back(new Bullet(playerX + 40, playerY - 10, PLAYER_BULLET, NORMAL));
            break;
        case LASER:
            bullets.push_back(new Bullet(playerX + 17, playerY - 10, PLAYER_BULLET, LASER));
            break;
    }
}

// 更新游戏状态：更新所有游戏对象的位置和状态
void GameWindow::update() {
    // 更新敌机
    for (auto it = enemies.begin(); it != enemies.end();) {
        (*it)->update();
        if ((*it)->isOutOfBounds()) {
            delete *it;
            it = enemies.erase(it);
        } else {
            if ((*it)->canShoot()) {
                bullets.push_back(new Bullet((*it)->getPos().x + 20, (*it)->getPos().y + 50, ENEMY_BULLET));
                (*it)->resetShootTimer();
            }
            ++it;
        }
    }
    
    // 更新BOSS
    if (boss && boss->isAlive()) {
        boss->update();
        if (boss->canShoot()) {
            int bossX = boss->getPos().x;
            int bossY = boss->getPos().y;
            
            // BOSS的四种射击模式
            switch (boss->getShootPattern()) {
                case 0: // 模式0：三发直线
                    bullets.push_back(new Bullet(bossX + 35, bossY + 80, ENEMY_BULLET));
                    bullets.push_back(new Bullet(bossX + 10, bossY + 80, ENEMY_BULLET));
                    bullets.push_back(new Bullet(bossX + 60, bossY + 80, ENEMY_BULLET));
                    break;
                case 1: // 模式1：扇形扩散
                    bullets.push_back(new Bullet(bossX + 40, bossY + 80, ENEMY_BULLET));
                    bullets.push_back(new Bullet(bossX + 20, bossY + 60, ENEMY_BULLET));
                    bullets.push_back(new Bullet(bossX + 60, bossY + 60, ENEMY_BULLET));
                    break;
                case 2: // 模式2：追踪弹（瞄准玩家）
                    {
                        int playerX = player->getPos().x + 25;
                        int dx = playerX - (bossX + 40);
                        int dy = player->getPos().y - bossY;
                        float angle = atan2(dy, dx);
                        for (int i = -1; i <= 1; i++) {
                            float offsetAngle = angle + i * 0.2;
                            Bullet* bullet = new Bullet(bossX + 40, bossY + 80, ENEMY_BULLET);
                            bullet->setDirection(cos(offsetAngle), sin(offsetAngle));
                            bullets.push_back(bullet);
                        }
                    }
                    break;
                case 3: // 模式3：螺旋弹幕（向8个方向发射）
                    for (int i = 0; i < 8; i++) {
                        float angle = (i * M_PI) / 4;
                        Bullet* bullet = new Bullet(bossX + 40, bossY + 40, ENEMY_BULLET);
                        bullet->setDirection(cos(angle), sin(angle));
                        bullets.push_back(bullet);
                    }
                    break;
            }
            
            boss->nextShootPattern();  // 切换到下一个射击模式
            boss->resetShootTimer();
        }
    }
    
    // 更新子弹
    for (auto it = bullets.begin(); it != bullets.end();) {
        (*it)->update();
        if ((*it)->isOutOfBounds()) {
            delete *it;
            it = bullets.erase(it);
        } else {
            ++it;
        }
    }
    
    // 更新掉落道具
    for (auto it = drops.begin(); it != drops.end();) {
        (*it)->update();
        if ((*it)->isOutOfBounds()) {
            delete *it;
            it = drops.erase(it);
        } else {
            ++it;
        }
    }
    
    // 生成敌机（没有BOSS时）
    if (!bossActive) {
        enemySpawnTimer++;
        if (enemySpawnTimer >= ENEMY_SPAWN_INTERVAL) {
            spawnEnemy();
            enemySpawnTimer = 0;
        }
    }
    
    // 检查是否生成BOSS
    spawnBoss();
    
    // 难度递增：每100分增加敌机速度
    if (currentEnemySpeed < MAX_ENEMY_SPEED && score >= lastSpeedIncreaseScore + 100) {
        currentEnemySpeed++;
        lastSpeedIncreaseScore = score;
    }
}

// 碰撞检测：检测所有可能的碰撞
void GameWindow::checkCollisions() {
    QRect playerRect = player->getRect();
    
    // 玩家与敌机碰撞
    for (auto enemyIt = enemies.begin(); enemyIt != enemies.end();) {
        if ((*enemyIt)->getRect().intersects(playerRect)) {
            player->takeDamage(20);  // 玩家受到20点伤害
            if (!player->isAlive()) {
                gameOver = true;
                return;
            }
            delete *enemyIt;
            enemyIt = enemies.erase(enemyIt);
        } else {
            ++enemyIt;
        }
    }
    
    // 子弹碰撞检测
    for (auto bulletIt = bullets.begin(); bulletIt != bullets.end();) {
        bool bulletRemoved = false;
        
        if ((*bulletIt)->getType() == PLAYER_BULLET) {
            // 玩家子弹与敌机碰撞
            for (auto enemyIt = enemies.begin(); enemyIt != enemies.end();) {
                if ((*bulletIt)->getRect().intersects((*enemyIt)->getRect())) {
                    (*enemyIt)->takeDamage(10);
                    if (!(*enemyIt)->isAlive()) {
                        spawnDrop((*enemyIt)->getPos().x, (*enemyIt)->getPos().y);
                        delete *enemyIt;
                        enemyIt = enemies.erase(enemyIt);
                        score += 10;  // 击杀敌机获得10分
                    } else {
                        ++enemyIt;
                    }
                    
                    delete *bulletIt;
                    bulletIt = bullets.erase(bulletIt);
                    bulletRemoved = true;
                    break;
                } else {
                    ++enemyIt;
                }
            }
            
            // 玩家子弹与BOSS碰撞
            if (!bulletRemoved && boss && boss->isAlive()) {
                if ((*bulletIt)->getRect().intersects(boss->getRect())) {
                    boss->takeDamage(10);
                    if (!boss->isAlive()) {
                        spawnBossDrop(boss->getPos().x + 40, boss->getPos().y + 60);
                        delete boss;
                        boss = nullptr;
                        bossActive = false;
                        score += 100;  // 击杀BOSS获得100分
                    }
                    delete *bulletIt;
                    bulletIt = bullets.erase(bulletIt);
                    bulletRemoved = true;
                }
            }
        } else {
            // 敌人子弹与玩家碰撞
            if ((*bulletIt)->getRect().intersects(playerRect)) {
                player->takeDamage(10);
                if (!player->isAlive()) {
                    gameOver = true;
                    return;
                }
                delete *bulletIt;
                bulletIt = bullets.erase(bulletIt);
                bulletRemoved = true;
            }
        }
        
        if (!bulletRemoved) {
            ++bulletIt;
        }
    }
    
    // 玩家与BOSS碰撞
    if (boss && boss->isAlive() && boss->getRect().intersects(playerRect)) {
        player->takeDamage(30);  // BOSS碰撞造成30点伤害
        if (!player->isAlive()) {
            gameOver = true;
            return;
        }
    }
    
    // 玩家拾取道具
    for (auto it = drops.begin(); it != drops.end();) {
        if ((*it)->getRect().intersects(playerRect)) {
            if ((*it)->getType() == HEALTH_DROP) {
                // 恢复生命值
                int newHealth = player->getHealth() + HEALTH_DROP_AMOUNT;
                if (newHealth > player->getMaxHealth()) {
                    newHealth = player->getMaxHealth();
                }
                player->takeDamage(player->getHealth() - newHealth);
            } else {
                // 获取随机特殊武器
                int randWeapon = rand() % 3;
                switch (randWeapon) {
                    case 0: currentWeapon = DOUBLE_SHOT; break;
                    case 1: currentWeapon = TRIPLE_SHOT; break;
                    case 2: currentWeapon = LASER; break;
                }
                weaponTimer = 300;  // 持续10秒(300帧)
            }
            delete *it;
            it = drops.erase(it);
        } else {
            ++it;
        }
    }
}

// 绘制玩家飞机
void GameWindow::drawPlayer(QPainter& painter) {
    QRect rect = player->getRect();
    
    // 绘制玩家飞机主体（蓝色三角形）
    QPolygonF triangle;
    triangle << QPointF(rect.x() + 25, rect.y())
             << QPointF(rect.x(), rect.y() + 50)
             << QPointF(rect.x() + 50, rect.y() + 50);
    
    painter.setBrush(QBrush(QColor(0, 200, 255)));
    painter.setPen(QPen(QColor(0, 150, 200), 2));
    painter.drawPolygon(triangle);
    
    // 绘制尾焰（橙色）
    painter.setBrush(QBrush(QColor(255, 100, 0)));
    painter.setPen(Qt::NoPen);
    painter.drawRect(rect.x() + 20, rect.y() + 50, 10, 15);
    
    // 绘制血条
    drawHealthBar(painter, rect.x(), rect.y() - 10, 50, 5, player->getHealth(), player->getMaxHealth(), QColor(0, 255, 0));
}

// 绘制所有敌机
void GameWindow::drawEnemies(QPainter& painter) {
    painter.setBrush(QBrush(QColor(255, 50, 50)));
    painter.setPen(QPen(QColor(200, 0, 0), 2));
    
    for (auto enemy : enemies) {
        QRect rect = enemy->getRect();
        
        // 绘制敌机（红色倒三角形）
        QPolygonF triangle;
        triangle << QPointF(rect.x() + 25, rect.y() + 50)
                 << QPointF(rect.x(), rect.y())
                 << QPointF(rect.x() + 50, rect.y());
        
        painter.drawPolygon(triangle);
        
        // 绘制血条
        drawHealthBar(painter, rect.x(), rect.y() - 10, 50, 5, enemy->getHealth(), enemy->getMaxHealth(), QColor(255, 0, 0));
    }
}

// 绘制BOSS
void GameWindow::drawBoss(QPainter& painter) {
    if (boss && boss->isAlive()) {
        QRect rect = boss->getRect();
        
        // 绘制BOSS主体（紫色五边形）
        painter.setBrush(QBrush(QColor(180, 50, 200)));
        painter.setPen(QPen(QColor(150, 0, 150), 3));
        
        QPolygonF bossShape;
        bossShape << QPointF(rect.x() + 40, rect.y() + 80)
                  << QPointF(rect.x(), rect.y() + 20)
                  << QPointF(rect.x() + 20, rect.y())
                  << QPointF(rect.x() + 60, rect.y())
                  << QPointF(rect.x() + 80, rect.y() + 20);
        
        painter.drawPolygon(bossShape);
        
        // 绘制BOSS中心装饰
        painter.setBrush(QBrush(QColor(255, 100, 150)));
        painter.drawRect(rect.x() + 30, rect.y() + 40, 20, 40);
        
        // 绘制血条
        drawHealthBar(painter, rect.x(), rect.y() - 15, 80, 8, boss->getHealth(), boss->getMaxHealth(), QColor(180, 50, 200));
        
        // 绘制BOSS标签
        painter.setPen(QPen(QColor(255, 255, 0)));
        painter.setFont(QFont("Arial", 14, QFont::Bold));
        painter.drawText(rect.x() + 25, rect.y() - 18, "BOSS");
    }
}

// 绘制所有子弹
void GameWindow::drawBullets(QPainter& painter) {
    for (auto bullet : bullets) {
        QRect rect = bullet->getRect();
        
        if (bullet->getType() == PLAYER_BULLET) {
            // 玩家子弹：激光为青色，普通为黄色
            if (bullet->getWeaponType() == LASER) {
                painter.setBrush(QBrush(QColor(0, 255, 255)));
                painter.setPen(QPen(QColor(0, 200, 255), 2));
            } else {
                painter.setBrush(QBrush(QColor(255, 255, 0)));
                painter.setPen(QPen(QColor(255, 200, 0), 1));
            }
        } else {
            // 敌人子弹：红色
            painter.setBrush(QBrush(QColor(255, 100, 100)));
            painter.setPen(QPen(QColor(255, 50, 50), 1));
        }
        
        painter.drawRect(rect);
    }
}

// 绘制所有掉落道具
void GameWindow::drawDrops(QPainter& painter) {
    for (auto drop : drops) {
        QRect rect = drop->getRect();
        
        if (drop->getType() == HEALTH_DROP) {
            // 生命道具：绿色圆形，带"+"符号
            painter.setBrush(QBrush(QColor(0, 255, 0)));
            painter.setPen(QPen(QColor(0, 200, 0), 2));
            painter.drawEllipse(rect);
            painter.setPen(QPen(QColor(255, 255, 255)));
            painter.setFont(QFont("Arial", 12, QFont::Bold));
            painter.drawText(rect.x() + 4, rect.y() + 15, "+");
        } else {
            // 武器道具：黄色圆形，带"W"符号
            painter.setBrush(QBrush(QColor(255, 200, 0)));
            painter.setPen(QPen(QColor(255, 150, 0), 2));
            painter.drawEllipse(rect);
            painter.setPen(QPen(QColor(255, 255, 255)));
            painter.setFont(QFont("Arial", 10, QFont::Bold));
            painter.drawText(rect.x() + 3, rect.y() + 14, "W");
        }
    }
}

// 绘制分数和游戏状态信息
void GameWindow::drawScore(QPainter& painter) {
    painter.setPen(QPen(QColor(255, 255, 255)));
    painter.setFont(QFont("Arial", 20, QFont::Bold));
    painter.drawText(10, 30, QString("分数: %1").arg(score));
    
    painter.setFont(QFont("Arial", 14));
    painter.drawText(10, 55, QString("生命: %1/%2").arg(player->getHealth()).arg(player->getMaxHealth()));
    
    // 显示当前武器类型
    QString weaponName = "普通";
    if (currentWeapon == DOUBLE_SHOT) weaponName = "双连发";
    else if (currentWeapon == TRIPLE_SHOT) weaponName = "三连发";
    else if (currentWeapon == LASER) weaponName = "激光";
    
    painter.drawText(10, 75, QString("武器: %1").arg(weaponName));
    if (weaponTimer > 0) {
        painter.drawText(10, 95, QString("武器剩余: %1s").arg(weaponTimer / 30));
    }
    
    // BOSS警告
    if (bossActive && boss && boss->isAlive()) {
        painter.setPen(QPen(QColor(255, 100, 200)));
        painter.setFont(QFont("Arial", 16, QFont::Bold));
        painter.drawText(WIDTH / 2 - 50, 30, "⚠ BOSS警告 ⚠");
    }
    
    // 操作提示
    painter.setFont(QFont("Arial", 12));
    painter.drawText(10, HEIGHT - 20, "WASD/方向键移动  空格射击  Q退出");
}

// 绘制游戏结束画面
void GameWindow::drawGameOver(QPainter& painter) {
    painter.setPen(QPen(QColor(255, 0, 0)));
    painter.setFont(QFont("Arial", 40, QFont::Bold));
    painter.drawText(WIDTH / 2 - 120, HEIGHT / 2 - 40, "游戏结束!");
    
    painter.setPen(QPen(QColor(255, 255, 255)));
    painter.setFont(QFont("Arial", 30, QFont::Bold));
    painter.drawText(WIDTH / 2 - 100, HEIGHT / 2 + 20, QString("最终分数: %1").arg(score));
    
    painter.setFont(QFont("Arial", 20));
    painter.drawText(WIDTH / 2 - 100, HEIGHT / 2 + 60, "按 R 重新开始");
}

// 绘制血条
void GameWindow::drawHealthBar(QPainter& painter, int x, int y, int width, int height, int currentHealth, int maxHealth, QColor color) {
    // 绘制背景
    painter.setPen(QPen(QColor(100, 100, 100), 1));
    painter.setBrush(QBrush(QColor(50, 50, 50)));
    painter.drawRect(x, y, width, height);
    
    // 计算血量百分比并绘制
    float healthPercent = (float)currentHealth / maxHealth;
    int healthWidth = (int)(width * healthPercent);
    
    painter.setPen(Qt::NoPen);
    painter.setBrush(QBrush(color));
    painter.drawRect(x, y, healthWidth, height);
}