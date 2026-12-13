// The server speaks English (its tests check these texts), the interface speaks Russian.
// Known messages are translated here; an unknown one is shown as is rather than hidden.
const EXACT = {
  'Cannot add dependency: cycle detected': 'Нельзя добавить связь: получится цикл',
  'Dependency already exists or task cannot depend on itself':
    'Такая связь уже есть, или задача ссылается сама на себя',
  'Cannot add dependency: the task is already completed, but the task it depends on is not':
    'Нельзя добавить связь: задача уже выполнена, а та, от которой она зависит, ещё нет',
  'Task not found': 'Задача не найдена',
  'One or both tasks not found': 'Задача не найдена',
  'Dependency not found': 'Связь не найдена',
  'Task name cannot be empty': 'Название не может быть пустым',
  'Task name cannot contain newline or carriage return characters':
    'Название не может содержать перенос строки',
  'Task priority must be in range [1, 10]': 'Приоритет должен быть от 1 до 10',
  'Task deadline must be a valid calendar date in YYYY-MM-DD format':
    'Дедлайн должен быть существующей датой в формате ГГГГ-ММ-ДД',
  "Task tags cannot contain ';', newline, or carriage return characters":
    'Теги не могут содержать «;» и перенос строки',
  'Task ID must be a positive integer': 'ID задачи должен быть положительным числом',
  'Task ID cannot be negative': 'ID задачи должен быть положительным числом',
  'JSON root must be an array of task objects': 'В JSON-файле должен быть массив задач',
  'Unknown format. Use \'csv\' or \'json\'': 'Поддерживаются только файлы CSV и JSON',
  'invalid integer ID': 'ID должен быть целым числом',
  'invalid integer priority': 'приоритет должен быть целым числом',
  'invalid status (expected true/false or 1/0)': 'статус должен быть true/false или 1/0',
  'Unclosed quotation mark': 'не закрыта кавычка',
  'Unexpected character after closing quote': 'лишний символ после закрывающей кавычки',
  'Unexpected quote inside unquoted field': 'кавычка внутри поля без кавычек',
}

const PATTERNS = [
  [/^Cannot complete task: complete these tasks first: (.+)$/, (m) => `Сначала выполните задачи ${m[1]}`],
  [/^Cannot reopen task: these completed tasks depend on it: (.+)$/, (m) => `Сначала снимите отметку с задач ${m[1]}`],
  [/^Task with ID (\d+) already exists$/, (m) => `Задача с ID ${m[1]} уже есть`],
  [/^CSV line (\d+): (.+)$/, (m) => `CSV, строка ${m[1]}: ${translateError(m[2])}`],
  [/^JSON item #(\d+): (.+)$/, (m) => `JSON, задача №${Number(m[1]) + 1}: ${translateError(m[2])}`],
  [/^JSON item #(\d+) must be an object$/, (m) => `JSON, задача №${Number(m[1]) + 1}: ожидался объект`],
  [/^missing or non-\w+ '(\w+)'$/, (m) => `нет поля «${m[1]}» или у него неверный тип`],
  [/^expected 5 or 6 columns, got (\d+)$/, (m) => `ожидалось 5 или 6 столбцов, а их ${m[1]}`],
  [/^duplicate task ID (\d+)$/, (m) => `ID ${m[1]} повторяется`],
  [/^Invalid JSON syntax/, () => 'Файл не похож на JSON: проверьте скобки и кавычки'],
  [/^Change applied but not saved to disk: (.+)$/, (m) => `Изменение сделано, но не сохранено на диск: ${m[1]}`],
]

export function translateError(message) {
  if (!message) return message
  if (EXACT[message]) return EXACT[message]
  for (const [pattern, build] of PATTERNS) {
    const match = message.match(pattern)
    if (match) return build(match)
  }
  return message
}
