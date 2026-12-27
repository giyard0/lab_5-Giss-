/*
 * Визуализация сортировок — Qt 5.15
 * Односвязный список
 *
 * Наглядный сценарий:
 *   1. Индексы двигаются (зелёный = i, жёлтый = j)
 *   2. После перемещения — мигание (красные)
 *   3. Затем сравнение / обмен
 *   4. Индекс продолжает движение
 */

#include <QApplication>
#include <QWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QSpinBox>
#include <QSlider>
#include <QPainter>
#include <QPaintEvent>
#include <QRandomGenerator>
#include <algorithm>
#include <vector>
#include <stdlib.h>
#include <time.h>

// ============================================================
struct Node {
    int   value;
    Node* next;
};

// Фазы визуализации одного шага
enum VisPhase {
    PhaseMove,      // индекс(ы) только что переместились
    PhaseBlink,     // мигаем сравниваемые элементы
    PhaseAction     // выполняем сравнение / обмен
};

// ============================================================

//Структура которя описывает текущее состояние шага. Посмотрите на параметры. Можно модифицировать
struct State {
    Node* head;//голова списка
    int   size;//сколько всего элементов в списке
    int   maxValue;//максимальное число (для высоты столбиков)

    int   algo;                 // 0 Bubble, 1 Your Method

    int   genMin;//нижняя граница генерации чисел
    int   genMax;//верхняя граница генерации чисел
    int   arrayType;//тип массива

    // Индексы алгоритма
    int   pass;//номер прохода
    Node* iNode;                // внешний индекс  → ЗЕЛЁНЫЙ
    Node* jNode;                // внутренний индекс → ЖЁЛТЫЙ
    Node* minNode;              // для Selection
    int   key;//запасная переменная
    bool  innerStarted;//флаг который говорит о том , что внутренний цикл bubble начался

    // Подсветка сравнения
    Node* comparing1;//первый эдем
    Node* comparing2;//второй элем

    // Управление фазами
    VisPhase phase;//текущ фаза
    int      blinkLeft;         // сколько тиков мигания осталось

    int   comparisons;//счетчик сравнений
    int   swaps;//счетчик обменов

    bool  running;//идет ли сортировка
    bool  finished;//завершена ли она
    int   speedMs;//задержка таймера
};


//Состояние объявляем глобальным
State g;

// ============================================================
//                     Для списка
// ============================================================

Node* createNode(int value)
{
    Node* n = new Node;
    n->value = value;
    n->next  = nullptr;
    return n;
}

// Подумайте, почему тут двойной указатель. Напришите ответ в комментариях кода
//двойной указатель используется , потому что нужно изменить сам указатель head в
//вызыввающем коде g.head обнулить
//если же передавать только Node* функция удалит память , но снаружи останется
//указатель,который хранит старый адрес , хотя память уже высвобождена
void clearList(Node** head)
{
    // Пока список не пуст запоминаю узел,сдвигаю голову и освобождаю память
        while (*head != nullptr) {
            Node* tmp = *head;//запом текущ голову во врем указ
            *head = (*head)->next;//сдвиг голов на следующ узел
            delete tmp;//освобождаем память старого узла
        }
        *head = nullptr;//обнуляем голову-список точно пустой
}

//Создание списка из массива
//строится односвязный список из переданного массива
//head передается через Node**,чтобы изменить именно g.head снаружи
void buildListFromArray(Node** head, int *mas, int size)
{
    *head = nullptr;//пустой список
    Node* tail = nullptr;//держим хвост , чтобы добавлять узлы в конец без обхода списка

    for (int i = 0; i < size; i++) {
        Node* n = createNode(mas[i]);//создаем узел со значением из массива
        if (*head == nullptr) {//если список пуст-узел станет головой
            *head = n;
            tail = n;
        } else {//иначе прицепояем узел после хвоста и сдвигается хвост
            tail->next = n;
            tail = n;
        }
    }

}

//поиск максимального числа в списке , чтобы затем нормировать высоту столбиков
int findMax(Node* head)
{
    if (!head) return 1;
    int m = head->value;
    for (Node* p = head->next; p; p = p->next)
        if (p->value > m) m = p->value;
    return m;
}

// ============================================================
//                     Генерация данных. Тут используем вашу функцию по генерации данных
// ============================================================

int * crateArray(int size, int minVal, int maxVal, int type)
{
    // Я выделяю память под временный массив
    int *mas = (int*)malloc(sizeof(int) * size);

    // на всякий случай если ввсети границы наоборот
    if (minVal > maxVal) {
        int tmp = minVal;
        minVal = maxVal;
        maxVal = tmp;
    }

    // Я инициализирую генератор псевдослучайных чисел.
    srand((unsigned)time(NULL));

    int i;
    switch (type) {
    case 0: // Случайный: числа из [minVal..maxVal]
        for (i = 0; i < size; i++)
            mas[i] = minVal + rand() % (maxVal - minVal + 1);
        break;

    case 1: { // Обратный порядок: maxVal, maxVal-1, ...
        // Я считаю, сколько уникальных чисел в диапазоне,
        // чтобы через % не выйти за границы.
        int range_size = maxVal - minVal + 1;
        for (i = 0; i < size; i++)
            mas[i] = maxVal - (i % range_size);
        break;
    }

    case 2: // Почти отсортированный: по возрастанию + один обмен
        for (i = 0; i < size; i++)
            mas[i] = minVal + i;

        if (size > 2) {
            int k = size / 2;
            int tmp = mas[k];
            mas[k] = mas[k + 1];
            mas[k + 1] = tmp;
        }
        break;

    case 3: { // Мало уникальных: три значения из диапазона
        int mid = (minVal + maxVal) / 2;
        for (i = 0; i < size; i++) {
            int choice = rand() % 3;
            if (choice == 0)      mas[i] = minVal;
            else if (choice == 1) mas[i] = mid;
            else                  mas[i] = maxVal;
        }
        break;
    }
    }

    return mas;
}



//!!!!Нужно сгенерировать данные , что бы увидеть результат!!!
void generateNewData()
{
    //Тут задается общее количество переменных. и генерируются данные
    const int SIZE = 16;
    //очищаю старый список , чтобы избежать утечек памяти при повторной генерации
    clearList(&g.head);

    // Я генерирую временный массив и строю из него односвязный список.
    int *arr = crateArray(SIZE, g.genMin, g.genMax, g.arrayType);
    buildListFromArray(&g.head, arr, SIZE);
    free(arr);// Я освобождаю временный массив, он больше не нужен
    //Инициализация состояния g
    g.size     = SIZE;
    g.maxValue = findMax(g.head);
    if (g.maxValue < 1) g.maxValue = 1;
}

// ============================================================
void resetAlgorithmState()
{
    g.pass         = 0;
    g.iNode        = g.head;
    g.jNode        = nullptr;
    g.minNode      = nullptr;
    g.key          = 0;
    g.innerStarted = false;

    g.comparing1   = nullptr;
    g.comparing2   = nullptr;

    g.phase        = PhaseMove;
    g.blinkLeft    = 0;

    g.comparisons  = 0;
    g.swaps        = 0;

    g.running      = false;
    g.finished     = false;
}

// ============================================================
//          ПОШАГОВЫЕ АЛГОРИТМЫ С ФАЗАМИ ВИЗУАЛИЗАЦИИ
//
//  Типичный цикл одного сравнения:
//    PhaseMove  → показали, куда переехали индексы (зелёный/жёлтый)
//    PhaseBlink → мигаем пару красным
//    PhaseAction→ делаем сравнение/обмен и готовим следующий ход
// ============================================================

void startBlink(Node* a, Node* b)//мигание для двух сравниваемых элементов
{
    g.comparing1 = a;
    g.comparing2 = b;
    g.blinkLeft  = 5;          // количество переключений
    g.phase      = PhaseBlink;
}

// -------------------- Bubble --------------------
bool stepBubble()
{
    if (!g.head || g.size < 2) return true;

    // --- PhaseMove: двигаем j ---
    if (g.phase == PhaseMove) {
        if (!g.innerStarted) {
            g.jNode = g.head;
            g.innerStarted = true;
            // показали начальное положение j
            return false;
        }

        if (g.jNode && g.jNode->next) {
            // Готовимся сравнивать текущую пару → запускаем мигание
            startBlink(g.jNode, g.jNode->next);
            return false;
        }

        // Конец прохода
        g.pass++;
        g.innerStarted = false;
        g.jNode = nullptr;
        g.comparing1 = g.comparing2 = nullptr;

        if (g.pass >= g.size - 1)
            return true;

        g.phase = PhaseMove;
        return false;
    }

    // --- PhaseBlink обрабатывается в onTimer (просто мигаем) ---

    // --- PhaseAction: реальное сравнение ---
    if (g.phase == PhaseAction) {
        g.comparing1 = g.jNode;
        g.comparing2 = g.jNode->next;
        g.comparisons++;

        if (g.jNode->value > g.jNode->next->value) {
            std::swap(g.jNode->value, g.jNode->next->value);
            g.swaps++;
        }

        // Сдвигаем j дальше
        g.jNode = g.jNode->next;
        g.comparing1 = g.comparing2 = nullptr;
        g.phase = PhaseMove;       // следующий тик покажет новое положение j
        return false;
    }

    return false;
}

// -------------------- Ваша сортировка -----------------
// -------------------- Алгоритм 1.2 -----------------
bool someSort()
{
    if (!g.head || g.size < 2) return true;

    // ФАЗА 1: Движение (проверяем, не дошли ли до конца, и готовим пару для сравнения)
    if (g.phase == PhaseMove) {
        // Если текущий iNode последний (или пустой), значит массив отсортирован.
        // Это аналог условия i < N - 1.
        if (g.iNode == nullptr || g.iNode->next == nullptr) {
            return true; // Сортировка завершена
        }

        // jNode это следующий элемент после iNode (аналог i + 1)
        g.jNode = g.iNode->next;

        // Запускаем мигание этих двух элементов
        startBlink(g.iNode, g.jNode);
        return false;
    }

    // ФАЗА 2 (PhaseBlink) обрабатывается автоматически в onTimer

    // ФАЗА 3: Действие ( сравнение и обмен)
    if (g.phase == PhaseAction) {
        g.comparisons++;

        // Если mas[i] > mas[i+1]
        if (g.iNode->value > g.jNode->value) {
            // Меняем местами значения
            int masi = g.iNode->value;
            g.iNode->value = g.jNode->value;
            g.jNode->value = masi;
            g.swaps++;


            //возврат указателя в самое начало
            g.iNode = g.head;

        } else {
            // Если обмена не было, просто идем дальше (аналог i++)
            g.iNode = g.iNode->next;
        }

        // Сбрасываем подсветку и переходим к фазе движения
        g.comparing1 = nullptr;
        g.comparing2 = nullptr;
        g.phase = PhaseMove;
        return false;
    }

    return false;
}
// -------------------- Insertion --------------------
//bool stepInsertion()
//{
    //Эта функция не нужна, убрать!

    //return false;
//}

// ============================================================
//                   Рисуем bars. Эту функцию смотрим внимательно
// ============================================================

void drawBars(QPainter &p, int w, int h)//рисуются столбики,из значения
{
    p.fillRect(0, 0, w, h, QColor(24, 24, 30));

    if (!g.head || g.size == 0) return;

    int gap = 3;
    int barW = (w - 24) / g.size - gap;
    if (barW < 6) barW = 6;

    int maxH = h - 52;
    int x = 12;

    bool blinkOn = (g.blinkLeft % 2 == 1);//четный либо нечетнвй тик мигания
//проходим по списку от головы до конца и рисуем каждый узел
    for (Node* node = g.head; node; node = node->next) {
        int barH = (node->value * maxH) / g.maxValue;//высота пропорц значению
        if (barH < 4) barH = 4;
        int y = h - barH - 32;

        QColor color(55, 140, 210);   // обычный

        // Жёлтый — внутренний индекс j
        if (node == g.jNode)
            color = QColor(240, 190, 40);

        // Зелёный — внешний индекс i (приоритет выше)
        if (node == g.iNode)
            color = QColor(45, 185, 85);

        // Красный — сравнение / мигание (самый высокий приоритет)
        if (node == g.comparing1 || node == g.comparing2) {
            if (g.phase == PhaseBlink && g.blinkLeft > 0)
                color = blinkOn ? QColor(255, 65, 65) : QColor(90, 30, 30);
            else
                color = QColor(230, 60, 60);
        }

        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(x, y, barW, barH, 4, 4);

        // значение
        p.setPen(QColor(220, 220, 220));
        p.setFont(QFont("Segoe UI", 9));
        p.drawText(x - 1, h - 24, barW + 2, 18,
                   Qt::AlignHCenter | Qt::AlignTop,
                   QString::number(node->value));

        x += barW + gap;
    }

    // Легенда
    p.setPen(QColor(160, 160, 160));
    p.setFont(QFont("Segoe UI", 10));
    p.drawText(12, 18, "Зелёный = i (внешний)    Жёлтый = j (внутренний)    Красный + мигание = сравнение");
}

// ============================================================
//                    Здесь виджеты. Нужны нам для организации визуального интерфейса. Это Классы.
// ============================================================

class Canvas : public QWidget
{
    Q_OBJECT
public:
    explicit Canvas(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumHeight(330);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        drawBars(p, width(), height());
    }
};

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    //Создаем окно
    MainWindow(QWidget *parent = nullptr) : QWidget(parent)
    {
        setWindowTitle("Визуализация сортировок — наглядные индексы (Qt 5.15)");
        resize(960, 660);

        comboAlgo = new QComboBox;
        comboAlgo->addItem("Bubble Sort");
        comboAlgo->addItem("Моя сортировка 1.2");



        comboType = new QComboBox;
        comboType->addItem("Случайный");
        comboType->addItem("Обратный порядок");
        comboType->addItem("Почти отсортированный");
        comboType->addItem("Мало уникальных");

        spinMin = new QSpinBox;
        spinMin->setRange(1, 999);
        spinMin->setValue(5);
        spinMin->setPrefix("от ");

        spinMax = new QSpinBox;
        spinMax->setRange(1, 999);
        spinMax->setValue(99);
        spinMax->setPrefix("до ");

        btnGenerate = new QPushButton("Сгенерировать");

        sliderSpeed = new QSlider(Qt::Horizontal);
        sliderSpeed->setRange(50, 800);
        sliderSpeed->setValue(220);
        sliderSpeed->setMinimumWidth(150);
        lblSpeed = new QLabel("220 мс");

        btnStart = new QPushButton("Старт");
        btnPause = new QPushButton("Пауза");
        btnReset = new QPushButton("Сброс");

        statsLabel = new QLabel;
        statsLabel->setStyleSheet("font-size: 14px; color: #e0e0e0; padding: 4px;");

        canvas = new Canvas;

        QHBoxLayout *row1 = new QHBoxLayout;
        row1->addWidget(new QLabel("Алгоритм:"));
        row1->addWidget(comboAlgo);
        row1->addSpacing(12);
        row1->addWidget(new QLabel("Тип:"));
        row1->addWidget(comboType);
        row1->addSpacing(8);
        row1->addWidget(spinMin);
        row1->addWidget(spinMax);
        row1->addWidget(btnGenerate);
        row1->addStretch();

        QHBoxLayout *row2 = new QHBoxLayout;
        row2->addWidget(new QLabel("Скорость:"));
        row2->addWidget(sliderSpeed);
        row2->addWidget(lblSpeed);
        row2->addSpacing(20);
        row2->addWidget(btnStart);
        row2->addWidget(btnPause);
        row2->addWidget(btnReset);
        row2->addStretch();

        QVBoxLayout *mainLay = new QVBoxLayout(this);
        mainLay->addLayout(row1);
        mainLay->addLayout(row2);
        mainLay->addWidget(statsLabel);
        mainLay->addWidget(canvas, 1);

        timer = new QTimer(this);

        connect(timer, &QTimer::timeout, this, &MainWindow::onTimer);

        connect(btnStart,    &QPushButton::clicked, this, &MainWindow::onStart);
        connect(btnPause,    &QPushButton::clicked, this, &MainWindow::onPause);
        connect(btnReset,    &QPushButton::clicked, this, &MainWindow::onReset);
        connect(btnGenerate, &QPushButton::clicked, this, &MainWindow::onGenerate);
        connect(comboAlgo,   QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &MainWindow::onAlgoChanged);
        connect(sliderSpeed, &QSlider::valueChanged, this, &MainWindow::onSpeedChanged);

        g.head = nullptr;
        g.genMin = 5;
        g.genMax = 99;
        g.arrayType = 0;
        g.speedMs = 220;
        g.algo = 0;

        generateNewData();
        resetAlgorithmState();
        updateStats();
        canvas->update();
    }

    ~MainWindow() { clearList(&(g.head)); }

private slots:
    void onTimer()
    {
        if (!g.running || g.finished) return;

        // ----- Фаза мигания -----
        if (g.phase == PhaseBlink) {
            if (g.blinkLeft > 0) {
                g.blinkLeft--;
                canvas->update();
                return;
            }
            // Мигание закончилось → переходим к действию
            g.phase = PhaseAction;
            // сразу выполняем действие в этом же тике
        }

        // ----- Движение индексов или действие -----
        bool done = false;

        // Разберитесь, как работает оператор switch!!!!!!!

        switch (g.algo) {
        case 0: done = stepBubble();     break;
        case 1:done=someSort();          break;

        }

        updateStats();
        canvas->update();

        if (done) {
            g.finished = true;
            g.running  = false;
            timer->stop();
            btnStart->setText("Старт");
            statsLabel->setText(statsLabel->text() + "   Готово");
        }
    }

    void onStart()
    {
        if (g.finished) {
            resetAlgorithmState();
            canvas->update();
        }
        g.running  = true;
        g.finished = false;
        timer->start(g.speedMs);
        btnStart->setText("Идёт...");
    }

    void onPause()
    {
        if (!g.running) return;
        g.running = false;
        timer->stop();
        btnStart->setText("Старт");
    }

    void onReset()
    {
        timer->stop();
        generateNewData();
        resetAlgorithmState();
        updateStats();
        canvas->update();
        btnStart->setText("Старт");
    }

    void onGenerate()
    {
        timer->stop();
        g.genMin    = spinMin->value();
        g.genMax    = spinMax->value();
        g.arrayType = comboType->currentIndex();
        generateNewData();
        resetAlgorithmState();
        updateStats();
        canvas->update();
        btnStart->setText("Старт");
    }

    void onAlgoChanged(int index)
    {
        g.algo = index;
        onReset();
    }

    void onSpeedChanged(int value)
    {
        g.speedMs = value;
        lblSpeed->setText(QString("%1 мс").arg(value));
        if (g.running)
            timer->setInterval(value);
    }

private:
    //Обновление статуса
    void updateStats()
    {
        // что здесь объявляем????
        const char* algoName = (g.algo == 0) ? "Bubble" : "Моя сортировка (1.2)";

        statsLabel->setText(
            QString("[%1]   Сравнений: %2    Обменов: %3    Элементов: %4")
                .arg(algoName)
                .arg(g.comparisons)
                .arg(g.swaps)
                .arg(g.size));
    }

    //Объявляем указатели на виджеты
    QComboBox   *comboAlgo;
    QComboBox   *comboType;
    QSpinBox    *spinMin;
    QSpinBox    *spinMax;
    QPushButton *btnGenerate;
    QSlider     *sliderSpeed;
    QLabel      *lblSpeed;
    QPushButton *btnStart;
    QPushButton *btnPause;
    QPushButton *btnReset;
    QLabel      *statsLabel;
    Canvas      *canvas;
    QTimer      *timer;
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setStyle("Fusion");

    MainWindow w;
    w.show();

    return app.exec();
}

#include "main.moc"
