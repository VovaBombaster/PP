using System;
using System.Net.Http;
using System.Text.Json;
using System.Threading.Tasks;
using System.Collections.Generic;

class Program
{
    static readonly HttpClient client = new HttpClient();
    const int DOWNLOAD_COUNT = 10; 

    static async Task Main(string[] args)
    {

        // асинхр
        Console.WriteLine("асинхронное выполнение:");
        var asyncStart = DateTime.Now;
        await DownloadImagesAsyncParallel();
        var asyncTime = (DateTime.Now - asyncStart).TotalMilliseconds;
        Console.WriteLine($"успех! время: {asyncTime:F0} мс\n");

        // синхр
        Console.WriteLine("Синхронное выполнение (последовательно):");
        var syncStart = DateTime.Now;
        DownloadImagesSync();
        var syncTime = (DateTime.Now - syncStart).TotalMilliseconds;
        Console.WriteLine($"успех! время: {syncTime:F0} мс\n");

        Console.WriteLine($"выйгрыш: {syncTime / asyncTime:F1} раз");

        Console.ReadKey();
    }

    static async Task DownloadImagesAsyncParallel()
    {
        List<Task> tasks = new List<Task>();

        for (int i = 0; i < DOWNLOAD_COUNT; i++)
        {
            tasks.Add(DownloadImageAsync(i + 1));
        }

        // ждем заверш-я всех задач одновременно
        await Task.WhenAll(tasks);
    }

    static void DownloadImagesSync()
    {
        for (int i = 0; i < DOWNLOAD_COUNT; i++)
        {
            DownloadImageSync(i + 1);
        }
    }

    // ас метод одной картинки
    static async Task DownloadImageAsync(int number)
    {
        try
        {
            string apiUrl = "https://dog.ceo/api/breeds/image/random";
            HttpResponseMessage response = await client.GetAsync(apiUrl);

            if (!response.IsSuccessStatusCode)
            {
                Console.WriteLine($"ошибка {response.StatusCode}: {apiUrl}");
                return;
            }

            string json = await response.Content.ReadAsStringAsync();
            var doc = JsonDocument.Parse(json);
            string imageUrl = doc.RootElement.GetProperty("message").GetString();

            Console.WriteLine($"начали загрузку: {imageUrl}");

            using (var imageResponse = await client.GetAsync(imageUrl))
            {
                if (!imageResponse.IsSuccessStatusCode)
                {
                    Console.WriteLine($"изображение недоступно: {imageUrl}");
                    return;
                }

                string fileName = $"dog_{number}.jpg";
                using (var fileStream = new FileStream(fileName, FileMode.Create, FileAccess.Write))
                {
                    await imageResponse.Content.CopyToAsync(fileStream);
                }

                Console.WriteLine($"изображение {imageUrl} загружено успешно");
            }
        }
        catch (Exception ex)
        {
            Console.WriteLine($" ошибка при загрузке {number}: {ex.Message}");
        }
    }

    // С
    static void DownloadImageSync(int number)
    {
        try
        {
            string apiUrl = "https://dog.ceo/api/breeds/image/random";
            HttpResponseMessage response = client.GetAsync(apiUrl).Result;

            if (!response.IsSuccessStatusCode)
            {
                Console.WriteLine($" Ошибка {response.StatusCode}: {apiUrl}");
                return;
            }

            string json = response.Content.ReadAsStringAsync().Result;
            var doc = JsonDocument.Parse(json);
            string imageUrl = doc.RootElement.GetProperty("message").GetString();

            Console.WriteLine($"Starting download from url: {imageUrl}");

            using (var imageResponse = client.GetAsync(imageUrl).Result)
            {
                if (!imageResponse.IsSuccessStatusCode)
                {
                    Console.WriteLine($"Изображение не доступно: {imageUrl}");
                    return;
                }

                string fileName = $"dog_sync_{number}.jpg";
                using (var fileStream = new FileStream(fileName, FileMode.Create, FileAccess.Write))
                {
                    imageResponse.Content.CopyToAsync(fileStream).Wait();
                }

                Console.WriteLine($"Image from {imageUrl} download successfully!");
            }
        }
        catch (Exception ex)
        {
            Console.WriteLine($"Ошибка при загрузке {number}: {ex.Message}");
        }
    }
}