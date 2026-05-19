#ifndef GAMEWINDOW_H
#define GAMEWINDOW_H

#include <QWidget>
#include <QTimer>
#include <QKeyEvent>
#include <QRect>
#include <vector>

using namespace std;

// 游戏常量定义
const int WIDTH = 800;                   // 游戏窗口宽度
const int HEIGHT = 600;                  // 游戏窗口高度
const int ENEMY_SPEED = 3;               // 敌机初始速度
const int PLAYER_SPEED = 15;             // 玩家移动速度
const int BULLET_SPEED = 8;              // 子弹速度
const int PLAYER_HEALTH = 100;           // 玩家初始生命值
const int ENEMY_HEALTH = 30;             // 敌机生命值
const int BOSS_HEALTH = 200;             // BOSS生命值
const int HEALTH_DROP_AMOUNT = 20;       // 生命道具恢复量
const int DROP_CHANCE = 20;              // 敌机掉落几率(百分比)

// 位置结构体
struct Position {
    int x;  // X坐标
    int y;  // Y坐标
    Position(int x = 0, int y = 0) : x(x), y(y) {}
};

// 游戏对象基类
class GameObject {
protected:
    Position pos;  // 对象位置
public:
    GameObject(int x, int y) : pos(x, y) {}
    virtual ~GameObject() {}
    
    Position getPos() const { return pos; }           // 获取位置
    virtual void update() = 0;                        // 更新逻辑
    virtual QRect getRect() const = 0;                // 获取碰撞矩形
};

// 玩家类
class Player : public GameObject {
private:
    int health;           // 当前生命值
    const int maxHealth;  // 最大生命值
public:
    Player(int x, int y) : GameObject(x, y), health(PLAYER_HEALTH), maxHealth(PLAYER_HEALTH) {}
    
    void update() override {}  // 玩家由键盘控制，无需update
    
    void moveLeft() { if (pos.x > 10) pos.x -= PLAYER_SPEED; }
    void moveRight() { if (pos.x < WIDTH - 60) pos.x += PLAYER_SPEED; }
    void moveUp() { if (pos.y > 10) pos.y -= PLAYER_SPEED; }
    void moveDown() { if (pos.y < HEIGHT - 60) pos.y += PLAYER_SPEED; }
    
    QRect getRect() const override { return QRect(pos.x, pos.y, 50, 50); }
    
    int getHealth() const { return health; }
    int getMaxHealth() const { return maxHealth; }
    void takeDamage(int damage) { health -= damage; }
    bool isAlive() const { return health > 0; }
};

// 敌机类
class Enemy : public GameObject {
private:
    int speed;            // 移动速度
    int health;           // 当前生命值
    const int maxHealth;  // 最大生命值
    int shootTimer;       // 射击计时器
    const int SHOOT_INTERVAL = 120;  // 射击间隔(帧数)
public:
    Enemy(int x, int y, int speed) : GameObject(x, y), speed(speed), health(ENEMY_HEALTH), maxHealth(ENEMY_HEALTH), shootTimer(0) {}
    
    void update() override { pos.y += speed; shootTimer++; }
    
    bool isOutOfBounds() const { return pos.y > HEIGHT; }
    
    QRect getRect() const override { return QRect(pos.x, pos.y, 50, 50); }
    
    int getHealth() const { return health; }
    int getMaxHealth() const { return maxHealth; }
    void takeDamage(int damage) { health -= damage; }
    bool isAlive() const { return health > 0; }
    
    bool canShoot() const { return shootTimer >= SHOOT_INTERVAL; }
    void resetShootTimer() { shootTimer = 0; }
};

// BOSS类
class Boss : public GameObject {
private:
    int health;           // 当前生命值
    const int maxHealth;  // 最大生命值
    int shootTimer;       // 射击计时器
    const int SHOOT_INTERVAL = 40;  // 射击间隔
    int moveDirection;    // 移动方向
    bool enteringScreen;  // 是否正在进入屏幕
    int shootPattern;     // 射击模式(0-3)
public:
    Boss(int x, int y) : GameObject(x, y), health(BOSS_HEALTH), maxHealth(BOSS_HEALTH), shootTimer(0), moveDirection(1), enteringScreen(true), shootPattern(0) {}
    
    void update() override {
        if (enteringScreen) {
            pos.y += 3;
            if (pos.y >= 50) enteringScreen = false;
        } else {
            pos.x += moveDirection * 4;
            if (pos.x <= 10 || pos.x >= WIDTH - 90) moveDirection *= -1;
        }
        shootTimer++;
    }
    
    int getShootPattern() const { return shootPattern; }
    void nextShootPattern() { shootPattern = (shootPattern + 1) % 4; }
    
    bool isOutOfBounds() const { return false; }
    
    QRect getRect() const override { return QRect(pos.x, pos.y, 80, 80); }
    
    int getHealth() const { return health; }
    int getMaxHealth() const { return maxHealth; }
    void takeDamage(int damage) { health -= damage; }
    bool isAlive() const { return health > 0; }
    
    bool canShoot() const { return shootTimer >= SHOOT_INTERVAL; }
    void resetShootTimer() { shootTimer = 0; }
};

// 掉落道具类型
enum DropType {
    HEALTH_DROP,         // 生命恢复道具
    SPECIAL_WEAPON_DROP  // 特殊武器道具
};

// 掉落道具类
class DropItem : public GameObject {
private:
    DropType type;  // 道具类型
    int speed;      // 下落速度
public:
    DropItem(int x, int y, DropType type) : GameObject(x, y), type(type), speed(2) {}
    
    void update() override { pos.y += speed; }
    
    bool isOutOfBounds() const { return pos.y > HEIGHT; }
    
    QRect getRect() const override { return QRect(pos.x, pos.y, 20, 20); }
    
    DropType getType() const { return type; }
};

// 武器类型
enum WeaponType {
    NORMAL,      // 普通子弹
    DOUBLE_SHOT, // 双连发
    TRIPLE_SHOT, // 三连发
    LASER        // 激光
};

// 子弹类型
enum BulletType {
    PLAYER_BULLET,  // 玩家子弹
    ENEMY_BULLET    // 敌人子弹
};

// 子弹类
class Bullet : public GameObject {
private:
    int speed;         // 子弹速度
    BulletType type;   // 子弹类型
    WeaponType weaponType;  // 武器类型
    float dx;          // 自定义方向X分量
    float dy;          // 自定义方向Y分量
    bool hasDirection; // 是否使用自定义方向
public:
    Bullet(int x, int y, BulletType type = PLAYER_BULLET, WeaponType weaponType = NORMAL) 
        : GameObject(x, y), speed(BULLET_SPEED), type(type), weaponType(weaponType), dx(0), dy(0), hasDirection(false) {}
    
    void update() override {
        if (hasDirection) {
            pos.x += dx * speed;
            pos.y += dy * speed;
        } else if (type == PLAYER_BULLET) {
            pos.y -= speed;
        } else {
            pos.y += speed;
        }
    }
    
    void setDirection(float x, float y) { dx = x; dy = y; hasDirection = true; }
    
    bool isOutOfBounds() const {
        if (hasDirection) return pos.x < 0 || pos.x > WIDTH || pos.y < 0 || pos.y > HEIGHT;
        if (type == PLAYER_BULLET) return pos.y < 0;
        return pos.y > HEIGHT;
    }
    
    QRect getRect() const override {
        if (weaponType == LASER) return QRect(pos.x, pos.y, 15, 40);
        return QRect(pos.x, pos.y, 10, 20);
    }
    
    BulletType getType() const { return type; }
    WeaponType getWeaponType() const { return weaponType; }
};

// 游戏主窗口类
class GameWindow : public QWidget {
    Q_OBJECT

private:
    Player* player;              // 玩家对象
    vector<Enemy*> enemies;      // 敌机列表
    vector<Bullet*> bullets;     // 子弹列表
    vector<DropItem*> drops;     // 掉落道具列表
    Boss* boss;                  // BOSS对象
    int score;                   // 当前分数
    bool gameOver;               // 游戏是否结束
    bool bossActive;             // BOSS是否活跃
    int enemySpawnTimer;         // 敌机生成计时器
    int bossSpawnScore;          // 下一个BOSS出现所需分数
    QTimer* gameTimer;           // 游戏主循环定时器
    const int ENEMY_SPAWN_INTERVAL = 50;  // 敌机生成间隔
    
    // 键盘状态
    bool leftPressed;
    bool rightPressed;
    bool upPressed;
    bool downPressed;
    
    // 难度递增相关
    int currentEnemySpeed;           // 当前敌机速度
    const int MAX_ENEMY_SPEED = 15;  // 敌机最大速度
    int lastSpeedIncreaseScore;      // 上次增加速度时的分数
    
    // 武器系统
    WeaponType currentWeapon;  // 当前武器类型
    int weaponTimer;           // 武器持续时间计时器

public:
    GameWindow(QWidget* parent = nullptr);
    ~GameWindow();
    
protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    
private slots:
    void gameLoop();
    
private:
    void spawnEnemy();
    void spawnBoss();
    void spawnDrop(int x, int y);
    void spawnBossDrop(int x, int y);
    void update();
    void checkCollisions();
    void drawPlayer(QPainter& painter);
    void drawEnemies(QPainter& painter);
    void drawBoss(QPainter& painter);
    void drawBullets(QPainter& painter);
    void drawDrops(QPainter& painter);
    void drawScore(QPainter& painter);
    void drawGameOver(QPainter& painter);
    void drawHealthBar(QPainter& painter, int x, int y, int width, int height, int currentHealth, int maxHealth, QColor color);
    void shoot();
};

#endif