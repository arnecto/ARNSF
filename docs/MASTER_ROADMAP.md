# ARNSF / ARNgine — Master Roadmap

**Версія документа:** 1.0\
**Статус:** Planning\
**Мова розробки:** C++23\
**Основна платформа на початку:** Windows\
**Система збірки:** CMake

---

# 1. Загальна концепція

Мета — створити власну відкриту екосистему для фізичного моделювання, симуляцій та 3D-візуалізації.

Початкова ідея — створити гру з надзвичайно реалістичним руйнуванням автомобілів, натхненну BeamNG.drive та The Matrix Awakens.

Згодом концепція розширилася: створити власний фізичний фреймворк, 3D-рушій та інструменти, які потенційно можна використовувати в ігровій індустрії, інженерії та кіно.

## Основні принципи

1. Висока фізична достовірність.

2. Ефективне використання RAM, VRAM та CPU.

3. Модульна архітектура.

4. Масштабованість від слабких комп'ютерів до потужних робочих станцій.

5. Можливість розширення на різні типи фізичних симуляцій.

6. Відкритий код і розвиток спільнотою.

7. Вимірювана продуктивність та перевірювані результати.

---

# 2. ARNSF — ARN Simulation Framework

**Пріоритет №1.**

Самостійний C++23-фреймворк для математичних, фізичних та інженерних симуляцій.

ARNSF повинен бути незалежним від ARNgine та інших графічних рушіїв.

## Етап 1. Foundation

- Налаштування GitHub-репозиторію.

- CMake та структура проєкту.

- C++23.

- Базова система логування.

- Конфігурація.

- Обробка помилок.

- Unit-тестування.

- CI/CD.

- Документація.

**Результат:** стабільний фундамент бібліотеки.

## Етап 2. Math Core

- Vector2, Vector3, Vector4.

- Matrix3, Matrix4.

- Quaternion.

- Transform.

- Coordinate Systems.

- Геометричні операції.

- Числова точність.

- Перевірка математичних операцій тестами.

**Результат:** власний математичний модуль.

## Етап 3. Physics & Dynamics

- Position, Velocity, Acceleration.

- Newton's Laws.

- Force.

- Mass.

- Momentum.

- Impulse.

- Torque.

- Angular Velocity.

- Inertia Tensor.

- Integration Methods.

**Результат:** базова система фізичної динаміки.

## Етап 4. Collision System

- Bounding Volumes.

- Broad Phase.

- Narrow Phase.

- Collision Detection.

- Contact Generation.

- Collision Response.

- Spatial Partitioning.

**Результат:** система виявлення та обробки зіткнень.

## Етап 5. Materials & Structural Physics

- Фізичні властивості матеріалів.

- Elasticity.

- Plasticity.

- Stiffness.

- Damping.

- Stress and Strain.

- Structural Elements.

- Node-Beam Models.

**Результат:** фундамент для моделювання деформацій.

## Етап 6. Deformation System

- Structural Deformation.

- Localized Deformation.

- Soft Body Foundations.

- Rigid Body Interaction.

- Damage Parameters.

- Structural Failure Models.

**Результат:** перші моделі фізично обґрунтованої деформації.

## Етап 7. Numerical Solvers

- Numerical Integration.

- Differential Equations.

- Constraint Solvers.

- Iterative Methods.

- Stability.

- Error Analysis.

- Solver Benchmarking.

**Результат:** можливість розв'язувати складніші фізичні задачі.

## Етап 8. Performance & Optimization

- Memory Management.

- Memory Pooling.

- Cache-Friendly Data Structures.

- Multithreading.

- SIMD.

- Profiling.

- Memory Diagnostics.

- Benchmark Suite.

- Масштабування деталізації симуляцій.

**Результат:** вимірюваний рівень продуктивності та контроль використання ресурсів.

## Етап 9. ARNSF v1.0

- Стабілізація API.

- Повна документація.

- Приклади використання.

- Тестове покриття.

- CI/CD.

- Ліцензія.

- Публічний реліз GitHub.

---

# 3. ARNgine — власний 3D Simulation Engine

**Пріоритет №2.**

Після отримання достатньо стабільного ARNSF починається розробка ARNgine.

Головна мета — створити 3D-середовище, яке використовує ARNSF для реалістичних фізичних симуляцій.

## Етап 1. Engine Foundation

- Архітектура рушія.

- Інтеграція ARNSF.

- Resource Management.

- Scene Management.

- Entity/Component System за потреби.

- Configuration.

- Logging.

## Етап 2. Rendering Foundation

- Вибір графічного API.

- Rendering Backend.

- 3D Viewport.

- Mesh Loading.

- Materials.

- Lighting.

- Camera System.

- Basic Shaders.

## Етап 3. Physics Integration

- Інтеграція фізичного ядра ARNSF.

- Rigid Body Simulation.

- Collision Integration.

- Physics Update Loop.

- Physics Debug Visualization.

- Performance Monitoring.

## Етап 4. Vehicle Simulation

- Vehicle Structure.

- Chassis.

- Suspension.

- Wheels and Tires.

- Engine and Transmission.

- Mass Distribution.

- Center of Mass.

- Vehicle Dynamics.

## Етап 5. Vehicle Destruction

- Hybrid Rigid Body + Soft Body.

- Structural Deformation.

- Body Panel Deformation.

- Component Damage.

- Functional Damage.

- Collision-Based Damage.

- Debris Simulation.

**Головна демонстраційна мета:** автомобіль, який фізично правдоподібно деформується під час зіткнення, а пошкодження впливають на його функціональність.

## Етап 6. World & Sandbox

- Environment System.

- Terrain.

- Static and Dynamic Objects.

- Vehicle Interaction.

- Simulation Controls.

- Replay System.

- Debug Tools.

## Етап 7. ARNgine Performance

- CPU Optimization.

- GPU Optimization.

- RAM and VRAM Optimization.

- LOD.

- Culling.

- Streaming.

- Adaptive Simulation.

- Benchmarking.

## Етап 8. ARNgine v0.1.0

Перший публічний прототип рушія з базовою фізикою, 3D-візуалізацією та автомобільною симуляцією.

---

# 4. ARN Studio — спеціалізований редактор

**Пріоритет №3. Довгостроковий проєкт.**

Повноцінний редактор для роботи з ARNgine.

Розробляти після того, як ARNgine отримає достатній функціонал, стабільну архітектуру та перших користувачів.

## Основні можливості

- 3D Viewport.

- Scene Hierarchy.

- Object Inspector.

- Physics Inspector.

- Material Editor.

- Vehicle Editor.

- Deformation Preview.

- Simulation Controls.

- Asset Browser.

- Performance Profiler.

---

# 5. ARN Vehicle Format

Спеціалізований формат `.arnvehicle`.

Мета — створити структурований формат автомобільних моделей для ARNgine.

Можливі дані:

- Геометрія.

- Матеріали.

- Маса.

- Центр мас.

- Інерційні характеристики.

- Структура кузова.

- Підвіска.

- Двигун.

- Трансмісія.

- Фізичні параметри матеріалів.

- Параметри деформації.

- Джерела даних.

- Статус достовірності параметрів.

Формат повинен зберігати інформацію про походження та достовірність фізичних параметрів.

---

# 6. AI Vehicle Builder

Інструмент для AI-assisted створення автомобільних моделей.

## Основні можливості

1. Аналіз відкритої технічної документації.

2. Аналіз креслень та схем.

3. Збір технічних характеристик.

4. Побудова геометрії.

5. Формування структури автомобіля.

6. Заповнення фізичних параметрів.

7. Генерація `.arnvehicle`.

8. Перевірка геометрії та фізичних даних.

9. Збереження джерел і рівня достовірності.

AI не повинен вигадувати невідомі інженерні параметри. Неперевірені значення мають бути явно позначені.

---

# 7. MCP та AI Skills

Інтеграція ARNgine з Codex та Claude Code.

Можливості:

- Створення об'єктів.

- Імпорт моделей.

- Налаштування фізики.

- Створення автомобілів.

- Запуск симуляцій.

- Перевірка параметрів.

- Аналіз результатів.

- Керування сценою через ARN Studio.

MCP Server та AI Skills розробляються після появи стабільного API редактора.

---

# 8. Інші сфери застосування

ARNSF та ARNgine не повинні бути обмежені автомобілями.

Потенційні напрями:

- Automotive Simulation.

- Robotics.

- Mechanical Engineering.

- Structural Simulation.

- Destruction Simulation.

- Game Development.

- Film & VFX.

- Digital Twins.

Для інженерного застосування обов'язковими будуть верифікація, валідація та порівняння результатів із реальними експериментами.

---

# 9. Порядок реалізації

1. Завершення поточних проєктів ARN Code та ARN Core.

2. ARNSF Foundation.

3. ARNSF Math Core.

4. ARNSF Physics & Dynamics.

5. ARNSF Collision.

6. ARNSF Materials & Deformation.

7. ARNSF Numerical Solvers.

8. ARNSF Performance & Optimization.

9. ARNSF v1.0.

10. ARNgine Foundation.

11. Rendering.

12. Physics Integration.

13. Vehicle Simulation.

14. Vehicle Destruction.

15. ARNgine v0.1.0.

16. Публічний розвиток та залучення спільноти.

17. ARN Studio.

18. ARN Vehicle Format.

19. AI Vehicle Builder.

20. MCP та AI Skills.

Етапи можуть уточнюватися залежно від результатів досліджень та тестування.

---

# 10. Основні правила розробки

- Не створювати всі підсистеми одночасно.

- Не жертвувати фізичною достовірністю заради красивої демонстрації.

- Не оптимізувати навмання — спочатку вимірювати.

- Не створювати власні реалізації всього лише заради того, щоб вони були власними.

- Ретельно перевіряти ліцензії сторонніх бібліотек.

- Підтримувати незалежність ARNSF від ARNgine.

- Кожен значний модуль повинен мати тести.

- Документувати архітектурні рішення.

- Випускати невеликі перевірені версії замість нескінченної розробки без релізів.

---

# Головна мета

Створити відкриту, модульну та високопродуктивну технологічну екосистему для фізичного моделювання, реалістичного руйнування та 3D-симуляцій.

**ARNSF — фундамент.\
ARNgine — симуляційний рушій.\
ARN Studio — інструмент для роботи з ним.**

Початкова мета — реалістичне руйнування автомобілів. Довгострокова мета — універсальна платформа фізичних симуляцій.
