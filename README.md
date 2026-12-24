<div dir="rtl">

# סימולטור Cache, ת"ב 2 במבנה מחשבים

סימולטור של זיכרון מטמון בשתי רמות (L1 ו-L2). התוכנית מקבלת תצורה וקובץ גישות, ומדפיסה את ה-miss rate של כל רמה ואת זמן הגישה הממוצע.

**סטטוס:** הקוד מתקמפל, אבל עוד לא נותן פלט נכון. חיפוש `TODO(roman)` בקוד מראה את כל מה שרומן צריך לעשות, ו-`TODO(ory)` את מה שאורי משלים.

## ארכיטקטורה

</div>

![Architecture](docs/architecture.png)

<div dir="rtl">

- המבנה **`Line`**: תא אחד בטבלה, כלומר המצב של בלוק אחד.
- המחלקה **`CacheLevel`**: רמה אחת. מחזיקה טבלה `Table[Set][Way]` ויודעת לחפש בה.
- המחלקה **`Memory`**: מחברת את L1, L2 וזמן הזיכרון, ומטפלת בגישה שלמה.
- הפונקציה **`main`**: קוראת את הקלט, מפעילה את `Memory` ומדפיסה.

הנתונים עצמם לא נשמרים, כי בודקים רק פגיעה או פספוס.

## UML

</div>

```mermaid
classDiagram
    class Memory {
        +bool WriteAllocate
        +int MemTime
        +CacheLevel L1
        +CacheLevel L2
        +Access(Address, IsWrite) PARTIAL
        +FetchFromRam(Address) TODO ory
        +EvictFromL2(Victim, Set) TODO ory
        +L1MissRate() TODO ory
        +L2MissRate() TODO ory
        +EvictFromL1(Victim, Set) TODO roman
        +AverageAccessTime() TODO roman
    }
    class CacheLevel {
        +int CacheSize
        +int OffsetBits
        +int SetBits
        +int WaysBits
        +int AccessTime
        +Line** Table
        +int Accesses
        +int Misses
        +unsigned long Tick
        +SetOf(Address) DONE
        +TagOf(Address) DONE
        +IsFound(Address) DONE
        +ChooseVictim(Address) TODO ory
        +AddressOf(Set, Tag) TODO ory
        +PlaceBlock(Cell, Tag) TODO roman
    }
    class Line {
        +bool Valid
        +bool Dirty
        +unsigned long Tag
        +unsigned long LastUsed
    }
    Memory *-- "2" CacheLevel : L1, L2
    CacheLevel *-- "sets x ways" Line : Table
```

<div dir="rtl">

## מה כבר עובד

אפשר להניח שהדברים האלה עובדים ולבנות עליהם:

| מה | הערות |
|---|---|
| בנאי והורס של `CacheLevel` ו-`Memory` | הטבלה מוקצית פעם אחת, וכל השורות מתחילות ריקות |
| `SetOf`, `TagOf` | מפרקות כתובת ל-set ול-tag, בנפרד לכל רמה |
| `IsFound` | מחזירה מצביע לשורה, או `nullptr` בפספוס. רק מחפשת ולא משנה כלום |
| `Access`, חלקית | סופרת גישות ופספוסים ומעדכנת LRU בפגיעה |

## מה רומן (roman) צריך לממש

את הפונקציות כותבים ב-`cacheSim.cpp`. ההצהרות וההסברים נמצאים ב-`memory.hpp`.

1. הפונקציה **`CacheLevel::PlaceBlock`**: כותבת בלוק חדש לתא. מסמנת `Valid`, מאפסת `Dirty`, שומרת את ה-tag ומעדכנת `LastUsed = ++Tick`.
2. הפונקציה **`Memory::EvictFromL1`**: מממשת Write Back. אם הבלוק שיוצא מ-L1 הוא dirty, מסמנים את העותק שלו ב-L2 כ-dirty **ומעדכנים שם את ה-LRU**. לא נוגעים במונים. משתמשת ב-`AddressOf` של אורי.
3. **הכתיבה בתוך `Access`** (ב-`memory.hpp`), כש-`IsWrite` הוא true:
   - פגיעה ב-L1: לסמן dirty ב-L1.
   - פספוס עם Write Allocate: אחרי הבאת הבלוק, לסמן dirty ב-L1.
   - פספוס עם No Write Allocate: לא מביאים את הבלוק. אם הוא ב-L2, מסמנים אותו שם dirty.
4. הפונקציה **`Memory::AverageAccessTime`**: סך כל המחזורים חלקי מספר הגישות. אפשר לחשב מהמונים `Accesses` ו-`Misses`, ומהזמנים `AccessTime` ו-`MemTime`.
5. הפונקציה **`main`**: ליצור `Memory` מהפרמטרים, לקרוא ל-`Access` בכל שורה, למלא את שלושת ערכי הפלט ולהסיר את הדפסות ה-DEBUG.

`PlaceBlock`, `AverageAccessTime` וה-`main` לא תלויים בקוד שחסר, ולכן כדאי להתחיל מהם.

## אורי: מה עוד לא עשיתי

1. הפונקציה **`ChooseVictim`**: בוחרת תא לבלוק חדש. קודם מקום ריק, ואם אין, השורה הישנה ביותר לפי LRU.
2. הפונקציה **`AddressOf`**: מחזירה את כתובת הבלוק מתוך set ו-tag.
3. הפונקציה **`FetchFromRam`**: מביאה בלוק אחרי פספוס ב-L1, קודם ל-L2 ואז ל-L1. אם הבלוק כבר ב-L2, מביאה אותו רק ל-L1.
4. הפונקציה **`EvictFromL2`**: שומרת על הכלה. בלוק שיוצא מ-L2 נמחק גם מ-L1.
5. **הקריאה ל-`FetchFromRam` מתוך `Access`**.
6. הפונקציות **`L1MissRate`, `L2MissRate`**, כולל טיפול בחלוקה ב-0.

## כללים שסיכמנו

- רק `Access` משנה את `Accesses` ו-`Misses`. פעולת writeback לא נספרת.
- בכל שימוש בשורה, קריאה או כתיבה, מעדכנים `LastUsed = ++Tick` עם ה-`Tick` של אותה רמה.
- **פעולת writeback מ-L1 מעדכנת את ה-LRU של L2.** המסמך לא אומר זאת, אבל דוגמה 3 יוצאת נכון רק כך.
- מטפלים קודם ב-L2 ורק אחר כך ב-L1, כי פינוי מ-L2 יכול לפנות מקום ב-L1.
- ה-set וה-tag של אותו בלוק שונים בין הרמות, ולכן עוברים ביניהן עם כתובת מלאה.
- שמות: כל מילה מתחילה באות גדולה, למשל `ChooseVictim`.
- כל הגדלים הם ב-log2, כמו בשורת הפקודה.

## קומפילציה והרצה

</div>

```bash
make
./cacheSim examples/example1_trace --mem-cyc 100 --bsize 3 --wr-alloc 1 --l1-size 4 --l1-assoc 1 --l1-cyc 1 --l2-size 6 --l2-assoc 0 --l2-cyc 5
```

<div dir="rtl">

הפלט הצפוי, אחרי שהכול ימומש:

</div>

```
L1miss=0.857 L2miss=0.917 AccTimeAvg=83.857
```

<div dir="rtl">

בתיקייה `examples` יש שלוש דוגמאות, עם פקודה, קובץ גישות ופלט צפוי. בכולן `wr-alloc` הוא 1, ולכן את No Write Allocate צריך לבדוק עם דוגמה שפותרים ביד.

## לפני ההגשה (30.12.2026, 23:55)

- מגישים רק את `cacheSim.cpp`, `memory.hpp` ו-`makefile`. מותר עד שני קובצי קוד, ולכן לא מוסיפים עוד קובץ.
- בודקים שהקוד מתקמפל ורץ במכונה הווירטואלית של הקורס.
- אורזים לפי הפורמט `hw2_ID1_ID2.tar.gz`.

</div>
