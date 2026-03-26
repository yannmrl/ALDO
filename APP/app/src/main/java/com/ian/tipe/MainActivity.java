package com.ian.tipe;

import androidx.appcompat.app.AppCompatActivity;

import android.content.Context;
import android.hardware.usb.UsbDeviceConnection;
import android.hardware.usb.UsbManager;
import android.net.ConnectivityManager;
import android.net.NetworkInfo;
import android.os.Build;
import android.os.Bundle;
import android.util.Log;
import android.webkit.JavascriptInterface;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.Toast;

import com.hoho.android.usbserial.driver.UsbSerialDriver;
import com.hoho.android.usbserial.driver.UsbSerialPort;
import com.hoho.android.usbserial.driver.UsbSerialProber;
import java.io.IOException;
import java.io.WriteAbortedException;
import java.nio.charset.StandardCharsets;
import java.util.List;

public class MainActivity extends AppCompatActivity
{
    private WebView webView;
    private final String TAG = "MAIN";
    private static final int WRITE_WAIT_MILLIS = 2000;
    private static final int READ_WAIT_MILLIS = 2000;
    private boolean connected = false;

    @Override
    protected void onCreate(Bundle savedInstanceState)
    {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        try
        {
            this.getSupportActionBar().hide();
        } catch (NullPointerException e) {}

        webView = (WebView) findViewById(R.id.webview);
        webView.setWebViewClient(new WebViewClient());
        webView.getSettings().setAllowFileAccess(true);
        //webView.getSettings().setBuiltInZoomControls(true);
        //webView.getSettings().setDisplayZoomControls(false);
        if (isNetworkAvailable())
            webView.loadUrl("https://yann.wysigot.com/tipe");
        else
            webView.loadUrl("file:///android_asset/offline.html");

        webView.getSettings().setJavaScriptEnabled(true);

        UsbManager manager = (UsbManager) getSystemService(Context.USB_SERVICE);

        class WebAppInterface
        {
            private Context mContext;

            public WebAppInterface(Context c) {
                this.mContext = c;
            }

            @JavascriptInterface
            public void showToast(String toast)
            {
                Toast.makeText(mContext, toast, Toast.LENGTH_SHORT).show();
            }

            @JavascriptInterface
            public void evalJS(String js)
            {
                webView.post(() -> {
                    webView.evaluateJavascript(js, null);
                });
            }

            @JavascriptInterface
            public void emptyEEPROM()
            {
                List<UsbSerialDriver> availableDrivers = UsbSerialProber.getDefaultProber().findAllDrivers(manager);
                if (availableDrivers.isEmpty())
                    return;

                UsbSerialDriver driver = availableDrivers.get(0);
                UsbDeviceConnection connection = manager.openDevice(driver.getDevice());
                if (connection == null)
                    return;

                UsbSerialPort port = driver.getPorts().get(0);
                try
                {
                    port.open(connection);
                    port.setParameters(9600, 8, UsbSerialPort.STOPBITS_1, UsbSerialPort.PARITY_NONE);

                    try
                    {
                        byte[] data;
                        data = "0".getBytes();
                        port.write(data, WRITE_WAIT_MILLIS);
                        showToast("EEPROM emptied");
                    }
                    catch (Exception e) {showToast("Could not empty EEPROM");}
                }
                catch (IOException e) {}
            }

            @JavascriptInterface
            public void checkSerial()
            {
                if (connected) return;
                // Find all available drivers from attached devices.
                List<UsbSerialDriver> availableDrivers = UsbSerialProber.getDefaultProber().findAllDrivers(manager);
                if (availableDrivers.isEmpty())
                {
                    //showToast("No devices available");
                    return;
                }

                // Open a connection to the first available driver.
                UsbSerialDriver driver = availableDrivers.get(0);
                UsbDeviceConnection connection = manager.openDevice(driver.getDevice());
                if (connection == null)
                {
                    //showToast("No devices available");
                    // add UsbManager.requestPermission(driver.getDevice(), ..) handling here
                    return;
                }

                UsbSerialPort port = driver.getPorts().get(0); // Most devices have just one port (port 0)
                try
                {
                    port.open(connection);
                    port.setParameters(9600, 8, UsbSerialPort.STOPBITS_1, UsbSerialPort.PARITY_NONE);
                    evalJS("connected = true; loading();");
                    connected = true;
                    showToast("Device connected");

                    try
                    {
//                        showToast("writing");
                        byte[] data;
                        data = "1".getBytes();
                        port.write(data, WRITE_WAIT_MILLIS);

                        try
                        {
//                            showToast("reading");
                            byte[] buffer;
                            StringBuilder sb = new StringBuilder();
                            sb.append("parse(\"");
                            String tmp = "";
                            int len = -1;
                            while (len == -1 || tmp.charAt(len-1) != 'E')
                            {
                                buffer = new byte[8192];
                                len = port.read(buffer, READ_WAIT_MILLIS);
                                tmp = new String(buffer, StandardCharsets.UTF_8);

                                for (int i = 0; i < len; i++)
                                    sb.append(tmp.charAt(i));
                            }

                            sb.append("\");");
                            String f = sb.toString();
                            evalJS(f);
                        }
                        catch (IOException e)
                        {
                            showToast("read-err: "+e.toString());
                        }
                    }
                    catch (Exception e)
                    {
                        showToast("write-err: "+e.toString());
                    }
                }
                catch(IOException e)
                {
                    showToast("Device not found");
                    e.printStackTrace();
                }

            }

            @JavascriptInterface
            public void checkConnection()
            {
                if (isNetworkAvailable())
                    webView.post(() -> {
                        webView.loadUrl("https://yann.wysigot.com/tipe");
                    });
            }

        }

        webView.addJavascriptInterface(new WebAppInterface(this), "Android");
    }

    private Boolean isNetworkAvailable()
    {
        ConnectivityManager connectivityManager = (ConnectivityManager)getSystemService(Context.CONNECTIVITY_SERVICE);
        if(connectivityManager.getNetworkInfo(ConnectivityManager.TYPE_MOBILE).getState() == NetworkInfo.State.CONNECTED ||
                connectivityManager.getNetworkInfo(ConnectivityManager.TYPE_WIFI).getState() == NetworkInfo.State.CONNECTED)
        return true;
        else return false;
    }
}