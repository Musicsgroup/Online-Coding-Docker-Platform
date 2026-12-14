$listener = New-Object System.Net.HttpListener
$listener.Prefixes.Add("http://127.0.0.1:3000/")
$listener.Start()
Write-Host "Backend running on http://127.0.0.1:3000"

while ($listener.IsListening) {
    try {
        $context = $listener.GetContext()
        $request = $context.Request
        $response = $context.Response
        
        $response.Headers.Add("Access-Control-Allow-Origin", "*")
        $response.Headers.Add("Access-Control-Allow-Headers", "*")

        if ($request.HttpMethod -eq "POST") {
            $reader = New-Object System.IO.StreamReader($request.InputStream)
            $code = $reader.ReadToEnd()
            Set-Content -Path "temp.cpp" -Value $code
            
            $output = (docker run --rm -v "${PWD}:/usr/src/app" cpp-compiler sh -c "g++ temp.cpp -o app && ./app") | Out-String
            
            $buffer = [System.Text.Encoding]::UTF8.GetBytes($output)
            $response.OutputStream.Write($buffer, 0, $buffer.Length)
        }
    } catch { }
    finally { 
        if ($context) { try { $context.Response.Close() } catch { } } 
    }
}