using System;
using System.IO;
using System.Text;
using System.Threading.Tasks;

class Program
{ 
    static async Task Main(string[] args) // т в
    {

        Console.Write("Введите путь к текстовому файлу: ");
        string filePath = Console.ReadLine();

        if (!File.Exists(filePath))
        {
            Console.WriteLine("Файл не найден!");
            return;
        }

        string text = await File.ReadAllTextAsync(filePath, Encoding.Default); //

        Console.Write("Введите символы для удаления: ");
        string charsToRemove = Console.ReadLine();

        foreach (char c in charsToRemove)
        {
            text = text.Replace(c.ToString(), "");
        }

        await File.WriteAllTextAsync(filePath, text, Encoding.Default); //

        Console.WriteLine("Символы удалены и файл сохранён!");
    }
}

//async ставится перед методом - разрешает использовать await внутри 
// await ставится перед асинхронной операицей - приостанавливает выполненеие метода пока олперация не завершмтя (поток не блокирует), то есть поток может заняться другим делом 
// после операции метод продолжает работать с результатом
// выполнять долгие операции не блокируя поток то есть он может выполнить другую операцию - интеерфейс не виснет. один поток может обсулживать много запрсоов
//task - это обьект который предстаялет собой асинхронную операцию позволяет запустить длит дейсвтие и получить результат позже не блокируя основной поток 