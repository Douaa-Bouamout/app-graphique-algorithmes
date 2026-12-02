/* ============================================================
 *  lang.c - Table de traductions FR / EN / AR
 *  IMPORTANT : ce fichier doit etre enregistre en UTF-8.
 * ============================================================ */
#include "lang.h"

static Lang current_lang = LANG_FR;

/* Colonnes : [FR, EN, AR] */
static const char *TEXTS[S_COUNT][LANG_COUNT] = {
    [S_WINDOW_TITLE] = {
        "Application d'algorithmes",
        "Algorithms Application",
        "تطبيق الخوارزميات"
    },
    [S_APP_TITLE] = {
        "Application d'algorithmes",
        "Algorithms Application",
        "تطبيق الخوارزميات"
    },
    [S_APP_SUBTITLE] = {
        "Tri  •  Listes chaînées  •  Arbres",
        "Sorting  •  Linked lists  •  Trees",
        "الفرز  •  القوائم المتسلسلة  •  الأشجار"
    },
    [S_HOME] = {
        "Accueil",
        "Home",
        "الرئيسية"
    },
    [S_LANGUAGE] = {
        "Langue",
        "Language",
        "اللغة"
    },

    [S_CARD_SORT] = {
        "Tri de tableaux",
        "Array sorting",
        "فرز المصفوفات"
    },
    [S_CARD_SORT_DESC] = {
        "Six algorithmes de tri, temps d'exécution et courbes",
        "Six sorting algorithms, running times and curves",
        "ست خوارزميات فرز، أزمنة التنفيذ والمنحنيات"
    },
    [S_CARD_LISTS] = {
        "Listes chaînées",
        "Linked lists",
        "القوائم المتسلسلة"
    },
    [S_CARD_LISTS_DESC] = {
        "Simples, doubles et circulaires",
        "Singly, doubly and circular",
        "بسيطة ومزدوجة ودائرية"
    },
    [S_CARD_TREES] = {
        "Arbres",
        "Trees",
        "الأشجار"
    },
    [S_CARD_TREES_DESC] = {
        "Arbres binaires de recherche (ABR)",
        "Binary search trees (BST)",
        "أشجار البحث الثنائية (ABR)"
    },
    [S_CARD_HELP] = {
        "Aide",
        "Help",
        "المساعدة"
    },
    [S_CARD_HELP_DESC] = {
        "Comment utiliser l'application",
        "How to use the application",
        "كيفية استخدام التطبيق"
    },

    [S_SOON] = {
        "Ce module sera ajouté à la prochaine étape.",
        "This module will be added in the next step.",
        "ستتم إضافة هذه الوحدة في الخطوة القادمة."
    },
    [S_HELP_TEXT] = {
        "1. Utilisez le menu à gauche pour ouvrir un module (Accueil, Tri, Listes, Arbres).\n"
        "2. Tri : générez ou saisissez un tableau, choisissez un algorithme puis « Trier » ou « Comparer ». L'onglet « Courbes » lance une campagne de mesures.\n"
        "3. Listes : choisissez le type (simple, double, circulaire), créez la liste, puis insérez, supprimez, recherchez ou parcourez.\n"
        "4. Arbres : construisez un arbre binaire de recherche, puis insérez, supprimez, recherchez ou lancez un parcours.\n"
        "5. La liste « Langue » (en bas du menu) change la langue de toute l'interface.",

        "1. Use the left menu to open a module (Home, Sorting, Lists, Trees).\n"
        "2. Sorting: generate or type an array, choose an algorithm, then \"Sort\" or \"Compare\". The \"Curves\" tab runs a measurement campaign.\n"
        "3. Lists: choose the type (singly, doubly, circular), create the list, then insert, delete, search or traverse.\n"
        "4. Trees: build a binary search tree, then insert, delete, search or run a traversal.\n"
        "5. The \"Language\" list (bottom of the menu) changes the language of the whole interface.",

        "١. استخدم القائمة الجانبية لفتح وحدة (الرئيسية، الفرز، القوائم، الأشجار).\n"
        "٢. الفرز: ولّد أو أدخل مصفوفة، اختر خوارزمية ثم «فرز» أو «مقارنة». تبويب «المنحنيات» يشغّل حملة قياسات.\n"
        "٣. القوائم: اختر النوع (بسيطة، مزدوجة، دائرية)، أنشئ القائمة ثم أدرج أو احذف أو ابحث أو تجوّل.\n"
        "٤. الأشجار: ابنِ شجرة بحث ثنائية ثم أدرج أو احذف أو ابحث أو شغّل تجوّلًا.\n"
        "٥. قائمة «اللغة» (أسفل القائمة الجانبية) تغيّر لغة الواجهة بالكامل."
    },

    /* ================= Page d'accueil ================= */
    [S_HERO_TAG] = {
        "Projet de structures de données",
        "Data structures project",
        "مشروع هياكل البيانات"
    },
    [S_HERO_TITLE] = {
        "Visualisez et comparez vos algorithmes",
        "Visualize and compare your algorithms",
        "صوّر وقارن خوارزمياتك"
    },
    [S_HERO_DESC] = {
        "Tri de tableaux, listes chaînées et arbres binaires de recherche, avec mesures de performance et courbes.",
        "Array sorting, linked lists and binary search trees, with performance measurements and curves.",
        "فرز المصفوفات والقوائم المتسلسلة وأشجار البحث الثنائية، مع قياسات الأداء والمنحنيات."
    },
    [S_HERO_START] = {
        "Commencer par le tri",
        "Start with sorting",
        "ابدأ بالفرز"
    },
    [S_HERO_HELP] = {
        "Voir l'aide",
        "View help",
        "عرض المساعدة"
    },
    [S_CHART_CAPTION] = {
        "Temps d'exécution selon la taille (exemple)",
        "Running time by size (example)",
        "زمن التنفيذ حسب الحجم (مثال)"
    },

    /* ================= Module Tri : libelles ================= */
    [S_SORT_DATA]        = { "Données", "Data", "البيانات" },
    [S_SORT_TYPE]        = { "Type", "Type", "النوع" },
    [S_SORT_SIZE]        = { "Taille", "Size", "الحجم" },
    [S_SORT_CONFIG]      = { "Configuration initiale", "Initial configuration", "الترتيب الابتدائي" },
    [S_CFG_RANDOM]       = { "Aléatoire", "Random", "عشوائي" },
    [S_CFG_SORTED]       = { "Déjà trié (croissant)", "Already sorted (ascending)", "مرتب تصاعديًا" },
    [S_CFG_REVERSED]     = { "Trié en ordre décroissant", "Sorted in descending order", "مرتب تنازليًا" },
    [S_SORT_GENERATE]    = { "Générer", "Generate", "توليد" },
    [S_SORT_MANUAL]      = { "Saisie manuelle", "Manual input", "إدخال يدوي" },
    [S_SORT_MANUAL_HINT] = { "ex. : 7 2 9 2 -1", "e.g. 7 2 9 2 -1", "مثال: 7 2 9 2 -1" },
    [S_SORT_APPLY]       = { "Valider la saisie", "Apply input", "اعتماد الإدخال" },
    [S_SORT_SECTION]     = { "Tri", "Sorting", "الفرز" },
    [S_SORT_ALGORITHM]   = { "Algorithme", "Algorithm", "الخوارزمية" },
    [S_SORT_ORDER]       = { "Ordre", "Order", "الترتيب" },
    [S_ORDER_ASC]        = { "Croissant", "Ascending", "تصاعدي" },
    [S_ORDER_DESC]       = { "Décroissant", "Descending", "تنازلي" },
    [S_SORT_RUN]         = { "Trier", "Sort", "فرز" },
    [S_SORT_COMPARE]     = { "Comparer les 6 méthodes", "Compare all 6 methods", "مقارنة الطرق الست" },
    [S_SORT_RESET]       = { "Réinitialiser", "Reset", "إعادة التعيين" },

    [S_ALGO_SELECTION]   = { "Tri par sélection", "Selection sort", "الفرز بالاختيار" },
    [S_ALGO_INSERTION]   = { "Tri par insertion", "Insertion sort", "الفرز بالإدراج" },
    [S_ALGO_BUBBLE]      = { "Tri à bulles", "Bubble sort", "الفرز الفقاعي" },
    [S_ALGO_MERGE]       = { "Tri fusion", "Merge sort", "الفرز بالدمج" },
    [S_ALGO_SHELL]       = { "Tri Shell", "Shell sort", "فرز شل" },
    [S_ALGO_QUICK]       = { "Tri rapide", "Quick sort", "الفرز السريع" },

    [S_INITIAL_ARRAY]    = { "Tableau initial", "Initial array", "المصفوفة الابتدائية" },
    [S_SORTED_ARRAY]     = { "Tableau trié", "Sorted array", "المصفوفة المرتبة" },
    [S_RESULTS]          = { "Résultats", "Results", "النتائج" },
    [S_COL_ALGO]         = { "Algorithme", "Algorithm", "الخوارزمية" },
    [S_COL_TIME]         = { "Temps moyen", "Average time", "الزمن المتوسط" },
    [S_COL_COMP]         = { "Comparaisons", "Comparisons", "المقارنات" },
    [S_COL_ASSIGN]       = { "Affectations", "Assignments", "عمليات الإسناد" },
    [S_COL_SORTED]       = { "Trié ?", "Sorted?", "مرتب؟" },
    [S_YES]              = { "oui", "yes", "نعم" },
    [S_NO]               = { "non", "no", "لا" },
    [S_EMPTY_ARRAY]      = { "(tableau vide)", "(empty array)", "(مصفوفة فارغة)" },
    [S_SIZE_INFO]        = { "%lu élément(s)  •  %s",
                             "%lu element(s)  •  %s",
                             "%lu عنصر  •  %s" },

    /* ================= Module Tri : messages ================= */
    [S_MSG_READY] = {
        "Prêt. Générez ou saisissez un tableau.",
        "Ready. Generate or enter an array.",
        "جاهز. قم بتوليد أو إدخال مصفوفة."
    },
    [S_MSG_GENERATED] = {
        "Tableau généré : %lu élément(s).",
        "Array generated: %lu element(s).",
        "تم توليد المصفوفة: %lu عنصر."
    },
    [S_MSG_MANUAL_OK] = {
        "Saisie validée : %lu valeur(s).",
        "Input accepted: %lu value(s).",
        "تم اعتماد الإدخال: %lu قيمة."
    },
    [S_MSG_NEED_DATA] = {
        "Générez ou saisissez d'abord un tableau.",
        "Generate or enter an array first.",
        "قم أولاً بتوليد أو إدخال مصفوفة."
    },
    [S_MSG_RUNNING] = {
        "Calcul en cours, veuillez patienter...",
        "Computing, please wait...",
        "جارٍ الحساب، يرجى الانتظار..."
    },
    [S_MSG_DONE_SORT] = {
        "Tri terminé : %s en %s.",
        "Sorting finished: %s in %s.",
        "اكتمل الفرز: %s في %s."
    },
    [S_MSG_DONE_COMPARE] = {
        "Comparaison terminée. Le plus rapide : %s (%s).",
        "Comparison finished. Fastest: %s (%s).",
        "اكتملت المقارنة. الأسرع: %s (%s)."
    },
    [S_MSG_RESET] = {
        "Résultats effacés. Le tableau initial est conservé.",
        "Results cleared. The initial array is kept.",
        "تم مسح النتائج. المصفوفة الابتدائية محفوظة."
    },
    [S_ERR_EMPTY] = {
        "Erreur : aucune valeur saisie.",
        "Error: no value entered.",
        "خطأ: لم يتم إدخال أي قيمة."
    },
    [S_ERR_BAD_TOKEN] = {
        "Erreur : la valeur n° %d (« %s ») est invalide pour ce type.",
        "Error: value #%d (\"%s\") is invalid for this type.",
        "خطأ: القيمة رقم %d («%s») غير صالحة لهذا النوع."
    },
    [S_ERR_TOO_MANY] = {
        "Erreur : trop de valeurs (maximum %d).",
        "Error: too many values (maximum %d).",
        "خطأ: عدد القيم كبير جدًا (الحد الأقصى %d)."
    },
    [S_ERR_MEMORY] = {
        "Erreur : mémoire insuffisante.",
        "Error: not enough memory.",
        "خطأ: الذاكرة غير كافية."
    },
    [S_ERR_SORT] = {
        "Erreur pendant le tri.",
        "Error while sorting.",
        "حدث خطأ أثناء الفرز."
    },

    /* ================= Module Tri : courbes ================= */
    [S_TAB_RESULTS]   = { "Résultats", "Results", "النتائج" },
    [S_TAB_CURVES]    = { "Courbes", "Curves", "المنحنيات" },
    [S_CURVE_METRIC]  = { "Mesure", "Measure", "القياس" },
    [S_CURVE_MAXSIZE] = { "Taille max", "Max size", "الحجم الأقصى" },
    [S_CURVE_LOG]     = { "Échelle logarithmique", "Logarithmic scale", "مقياس لوغاريتمي" },
    [S_CURVE_RUN]     = { "Lancer la campagne", "Run the campaign", "بدء الحملة" },
    [S_CURVE_CSV]     = { "Exporter CSV", "Export CSV", "تصدير CSV" },
    [S_CURVE_PNG]     = { "Exporter PNG", "Export PNG", "تصدير PNG" },
    [S_CURVE_HINT] = {
        "La campagne utilise le type, la configuration et l'ordre choisis à gauche.",
        "The campaign uses the type, configuration and order chosen on the left.",
        "تستخدم الحملة النوع والترتيب الابتدائي والاتجاه المحددة في اللوحة الجانبية."
    },
    [S_CURVE_EMPTY] = {
        "Lancez la campagne pour tracer les courbes.",
        "Run the campaign to draw the curves.",
        "ابدأ الحملة لرسم المنحنيات."
    },
    [S_CURVE_INFO] = {
        "Campagne : %s  •  %s  •  %s",
        "Campaign: %s  •  %s  •  %s",
        "الحملة: %s  •  %s  •  %s"
    },
    [S_AXIS_SIZE] = { "Taille n", "Size n", "الحجم n" },
    [S_MSG_CAMP_RUNNING] = {
        "Campagne en cours : %d / %d mesures...",
        "Campaign running: %d / %d measurements...",
        "الحملة جارية: %d / %d قياسًا..."
    },
    [S_MSG_CAMP_DONE] = {
        "Campagne terminée : %lu mesures.",
        "Campaign finished: %lu measurements.",
        "اكتملت الحملة: %lu قياسًا."
    },
    [S_MSG_EXPORT_OK] = {
        "Fichier enregistré : %s",
        "File saved: %s",
        "تم حفظ الملف: %s"
    },
    [S_ERR_EXPORT] = {
        "Erreur : impossible d'écrire le fichier.",
        "Error: unable to write the file.",
        "خطأ: تعذّرت كتابة الملف."
    },
    [S_DLG_SAVE_CSV] = { "Enregistrer le CSV", "Save the CSV file", "حفظ ملف CSV" },
    [S_DLG_SAVE_PNG] = { "Enregistrer l'image", "Save the image", "حفظ الصورة" },
    [S_DLG_CANCEL]   = { "Annuler", "Cancel", "إلغاء" },
    [S_DLG_SAVE]     = { "Enregistrer", "Save", "حفظ" },

    /* ---- Module Listes (etape 6) ---- */
    [S_LIST_TYPE] = { "Type de liste", "List type", "نوع القائمة" },
    [S_LIST_SIMPLE] = { "Simplement chaînée", "Singly linked", "بسيطة الربط" },
    [S_LIST_DOUBLE] = { "Doublement chaînée", "Doubly linked", "مزدوجة الربط" },
    [S_LIST_CIRC] = { "Circulaire", "Circular", "دائرية" },
    [S_LIST_TAIL_PTR] = { "Garder un pointeur de queue", "Keep a tail pointer", "الاحتفاظ بمؤشر الذيل" },
    [S_LIST_CREATE_SEC] = { "Création", "Creation", "الإنشاء" },
    [S_LIST_VALUES] = { "Valeurs entières (séparées par des espaces)", "Integer values (separated by spaces)", "أعداد صحيحة (مفصولة بفراغات)" },
    [S_LIST_CREATE] = { "Créer la liste", "Create the list", "إنشاء القائمة" },
    [S_LIST_RANDOM_COUNT] = { "Nombre de valeurs aléatoires", "Number of random values", "عدد القيم العشوائية" },
    [S_LIST_RANDOM] = { "Générer aléatoirement", "Generate randomly", "توليد عشوائي" },
    [S_LIST_OPS] = { "Opérations", "Operations", "العمليات" },
    [S_LIST_VALUE] = { "Valeur", "Value", "القيمة" },
    [S_LIST_POSITION] = { "Position (à partir de 0)", "Position (from 0)", "الموضع (ابتداءً من 0)" },
    [S_LIST_INS_HEAD] = { "Insérer au début", "Insert at start", "إدراج في البداية" },
    [S_LIST_INS_TAIL] = { "Insérer à la fin", "Insert at end", "إدراج في النهاية" },
    [S_LIST_INS_POS] = { "Insérer à la position", "Insert at position", "إدراج في الموضع" },
    [S_LIST_DEL_VAL] = { "Supprimer la valeur", "Delete the value", "حذف القيمة" },
    [S_LIST_DEL_POS] = { "Supprimer la position", "Delete the position", "حذف الموضع" },
    [S_LIST_SEARCH] = { "Rechercher la valeur", "Search the value", "بحث عن القيمة" },
    [S_LIST_TRAV_FWD] = { "Parcourir →", "Traverse →", "تجوّل →" },
    [S_LIST_TRAV_BWD] = { "Parcourir ←", "Traverse ←", "تجوّل ←" },
    [S_LIST_CLEAR] = { "Vider la liste", "Clear the list", "إفراغ القائمة" },
    [S_LIST_EMPTY] = { "Liste vide", "Empty list", "قائمة فارغة" },
    [S_LIST_HEAD] = { "tête", "head", "الرأس" },
    [S_LIST_TAIL] = { "queue", "tail", "الذيل" },
    [S_LIST_LOOP] = { "retour vers la tête", "back to the head", "عودة إلى الرأس" },
    [S_LIST_COUNT] = { "Éléments : %lu", "Elements: %lu", "عدد العناصر: %lu" },
    [S_LIST_COST] = { "Dernier coût : %lu nœud(s) parcouru(s)", "Last cost: %lu node(s) visited", "آخر كلفة: %lu عقدة تمت زيارتها" },
    [S_LIST_NO_COST] = { "Dernier coût : -", "Last cost: -", "آخر كلفة: -" },
    [S_MSG_L_READY] = { "Choisissez un type de liste puis créez-la.", "Choose a list type, then create it.", "اختر نوع القائمة ثم أنشئها." },
    [S_MSG_L_CREATED] = { "Liste créée : %lu élément(s).", "List created: %lu element(s).", "تم إنشاء القائمة: %lu عنصر." },
    [S_MSG_L_INSERTED] = { "Valeur %d insérée à la position %lu.", "Value %d inserted at position %lu.", "تم إدراج القيمة %d في الموضع %lu." },
    [S_MSG_L_DELETED] = { "Valeur %d supprimée (position %lu).", "Value %d deleted (position %lu).", "تم حذف القيمة %d (الموضع %lu)." },
    [S_MSG_L_FOUND] = { "Valeur %d trouvée à la position %lu.", "Value %d found at position %lu.", "القيمة %d موجودة في الموضع %lu." },
    [S_MSG_L_NOTFOUND] = { "Valeur %d absente de la liste.", "Value %d is not in the list.", "القيمة %d غير موجودة في القائمة." },
    [S_MSG_L_TRAVERSED] = { "Parcours de %lu nœud(s) terminé.", "Traversal of %lu node(s) finished.", "انتهى تجوّل %lu عقدة." },
    [S_MSG_L_TRAVERSED_CIRC] = { "Parcours de %lu nœud(s) puis retour à la tête : arrêt (pas de boucle infinie).", "Traversed %lu node(s), then back to the head: stop (no infinite loop).", "تم تجوّل %lu عقدة ثم العودة إلى الرأس: توقف (لا حلقة لا نهائية)." },
    [S_MSG_L_CLEARED] = { "Liste vidée.", "List cleared.", "تم إفراغ القائمة." },
    [S_MSG_L_TYPE] = { "Type changé : la liste a été vidée.", "Type changed: the list was cleared.", "تم تغيير النوع: تم إفراغ القائمة." },
    [S_ERR_L_VALUE] = { "Valeur invalide : entrez un nombre entier.", "Invalid value: enter an integer.", "قيمة غير صالحة: أدخل عددًا صحيحًا." },
    [S_ERR_L_POS] = { "Position invalide (de 0 à %lu).", "Invalid position (from 0 to %lu).", "موضع غير صالح (من 0 إلى %lu)." },
    [S_ERR_L_EMPTY] = { "La liste est vide.", "The list is empty.", "القائمة فارغة." },
    [S_ERR_L_FULL] = { "Liste pleine (maximum %d éléments).", "List is full (maximum %d elements).", "القائمة ممتلئة (الحد الأقصى %d عنصر)." },

    /* ---- Module Arbres (etape 7) ---- */
    [S_TREE_BUILD_SEC] = { "Construction", "Construction", "البناء" },
    [S_TREE_BUILD] = { "Construire l'arbre", "Build the tree", "بناء الشجرة" },
    [S_TREE_INSERT] = { "Insérer la clé", "Insert the key", "إدراج المفتاح" },
    [S_TREE_DELETE] = { "Supprimer la clé", "Delete the key", "حذف المفتاح" },
    [S_TREE_SEARCH] = { "Rechercher la clé", "Search the key", "بحث عن المفتاح" },
    [S_TREE_TRAV_SEC] = { "Parcours", "Traversals", "التجوّل" },
    [S_TREE_PRE] = { "Préfixe", "Preorder", "سابق (Préfixe)" },
    [S_TREE_IN] = { "Infixe", "Inorder", "متوسط (Infixe)" },
    [S_TREE_POST] = { "Postfixe", "Postorder", "لاحق (Postfixe)" },
    [S_TREE_LEVEL] = { "En largeur", "Level order", "بالعرض" },
    [S_TREE_RESET] = { "Réinitialiser", "Reset", "إعادة التهيئة" },
    [S_TREE_EMPTY] = { "Arbre vide", "Empty tree", "شجرة فارغة" },
    [S_TREE_STATS] = { "Nœuds : %lu   Hauteur : %lu   Feuilles : %lu", "Nodes: %lu   Height: %lu   Leaves: %lu", "العقد: %lu   الارتفاع: %lu   الأوراق: %lu" },
    [S_MSG_T_READY] = { "Construisez un arbre ou insérez des clés.", "Build a tree or insert keys.", "ابنِ شجرة أو أدرج مفاتيح." },
    [S_MSG_T_BUILT] = { "Arbre construit : %lu clé(s), %lu doublon(s) ignoré(s).", "Tree built: %lu key(s), %lu duplicate(s) ignored.", "تم بناء الشجرة: %lu مفتاح، %lu مكرر تم تجاهله." },
    [S_MSG_T_INSERTED] = { "Clé %d insérée.", "Key %d inserted.", "تم إدراج المفتاح %d." },
    [S_ERR_T_DUP] = { "La clé %d existe déjà (doublons refusés).", "Key %d already exists (duplicates refused).", "المفتاح %d موجود مسبقًا (المكررات مرفوضة)." },
    [S_MSG_T_FOUND] = { "Clé %d trouvée. Chemin : %s", "Key %d found. Path: %s", "المفتاح %d موجود. المسار: %s" },
    [S_MSG_T_NOTFOUND] = { "Clé %d absente. Chemin suivi : %s", "Key %d not found. Path followed: %s", "المفتاح %d غير موجود. المسار المتبع: %s" },
    [S_MSG_T_DEL_LEAF] = { "Clé %d supprimée (cas : feuille).", "Key %d deleted (case: leaf).", "تم حذف المفتاح %d (الحالة: ورقة)." },
    [S_MSG_T_DEL_ONE] = { "Clé %d supprimée (cas : un seul enfant, remplacée par cet enfant).", "Key %d deleted (case: one child, replaced by that child).", "تم حذف المفتاح %d (الحالة: ابن واحد، استُبدل بابنه)." },
    [S_MSG_T_DEL_TWO] = { "Clé %d supprimée (cas : deux enfants, remplacée par le successeur %d).", "Key %d deleted (case: two children, replaced by successor %d).", "تم حذف المفتاح %d (الحالة: ابنان، استُبدل بالخلف %d)." },
    [S_MSG_T_TRAV] = { "Parcours %s terminé.", "%s traversal finished.", "انتهى التجوّل %s." },
    [S_MSG_T_RESET] = { "Arbre réinitialisé.", "Tree reset.", "تمت إعادة تهيئة الشجرة." },
    [S_ERR_T_EMPTY] = { "L'arbre est vide.", "The tree is empty.", "الشجرة فارغة." },
    [S_ERR_T_FULL] = { "Arbre plein (maximum %d clés).", "Tree is full (maximum %d keys).", "الشجرة ممتلئة (الحد الأقصى %d مفتاح)." },
    [S_TREE_KIND] = { "Type d'arbre", "Tree type", "نوع الشجرة" },
    [S_TREE_K_GEN] = { "Arbre général", "General tree", "شجرة عامة" },
    [S_TREE_K_BIN] = { "Arbre binaire", "Binary tree", "شجرة ثنائية" },
    [S_TREE_K_BST] = { "Arbre binaire de recherche (ABR)", "Binary search tree (BST)", "شجرة بحث ثنائية (BST)" },
    [S_TREE_K_RB] = { "Arbre rouge-noir", "Red-black tree", "شجرة حمراء-سوداء" },
    [S_TREE_PARENT] = { "Clé du parent (vide si l'arbre est vide)", "Parent key (empty if the tree is empty)", "مفتاح الأب (فارغ إذا كانت الشجرة فارغة)" },
    [S_TREE_SIDE] = { "Côté", "Side", "الجهة" },
    [S_TREE_LEFT] = { "Gauche", "Left", "يسار" },
    [S_TREE_RIGHT] = { "Droite", "Right", "يمين" },
    [S_TREE_HINT_GEN] = { "Construire : remplissage par niveaux, 3 enfants au plus par nœud.", "Build: level-by-level fill, at most 3 children per node.", "البناء: ملء مستوى بمستوى، 3 أبناء كحد أقصى لكل عقدة." },
    [S_TREE_HINT_BIN] = { "Construire : arbre complet rempli par niveaux (l'ordre des valeurs compte).", "Build: complete tree filled level by level (value order matters).", "البناء: شجرة كاملة تُملأ مستوى بمستوى (ترتيب القيم مهم)." },
    [S_TREE_STATS_RB] = { "Nœuds : %lu   Hauteur : %lu   Feuilles : %lu   Hauteur noire : %lu", "Nodes: %lu   Height: %lu   Leaves: %lu   Black height: %lu", "العقد: %lu   الارتفاع: %lu   الأوراق: %lu   الارتفاع الأسود: %lu" },
    [S_MSG_T_ADDED] = { "Clé %d ajoutée sous le parent %d.", "Key %d added under parent %d.", "تمت إضافة المفتاح %d تحت الأب %d." },
    [S_MSG_T_ADDED_ROOT] = { "Clé %d ajoutée comme racine.", "Key %d added as the root.", "تمت إضافة المفتاح %d كجذر." },
    [S_ERR_T_PARENT] = { "Parent %d introuvable.", "Parent %d not found.", "الأب %d غير موجود." },
    [S_ERR_T_SLOT] = { "Le côté choisi du parent %d est déjà occupé.", "The chosen side of parent %d is already taken.", "الجهة المختارة من الأب %d مشغولة." },
    [S_MSG_T_DEL_SUB] = { "Clé %d supprimée avec son sous-arbre (%lu nœud(s)).", "Key %d deleted with its subtree (%lu node(s)).", "تم حذف المفتاح %d مع شجرته الفرعية (%lu عقدة)." },
    [S_MSG_T_RB_INS] = { "Clé %d insérée : %lu rotation(s), %lu recoloration(s).", "Key %d inserted: %lu rotation(s), %lu recoloring(s).", "تم إدراج المفتاح %d: %lu دوران، %lu إعادة تلوين." },
    [S_MSG_T_RB_DEL] = { "Clé %d supprimée : %lu rotation(s), %lu recoloration(s).", "Key %d deleted: %lu rotation(s), %lu recoloring(s).", "تم حذف المفتاح %d: %lu دوران، %lu إعادة تلوين." },
    [S_LIST_SORT_SEC] = { "Tri de la liste", "Sort the list", "ترتيب القائمة" },
    [S_LIST_SORT_RUN] = { "Trier la liste", "Sort the list", "رتّب القائمة" },
    [S_MSG_L_SORTED] = { "Liste triée (%s, %s) : %lu comparaison(s), %lu affectation(s).", "List sorted (%s, %s): %lu comparison(s), %lu assignment(s).", "تم ترتيب القائمة (%s, %s): %lu مقارنة، %lu إسناد." }
};

void lang_set(Lang l)
{
    if (l >= 0 && l < LANG_COUNT)
        current_lang = l;
}

Lang lang_get(void)
{
    return current_lang;
}

int lang_is_rtl(void)
{
    return current_lang == LANG_AR;
}

const char *tr(StrId id)
{
    if (id < 0 || id >= S_COUNT)
        return "?";
    const char *s = TEXTS[id][current_lang];
    return s ? s : "?";
}
