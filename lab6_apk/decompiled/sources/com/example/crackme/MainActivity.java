package com.example.crackme;

import android.app.Activity;
import android.os.Bundle;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Toast;

/* JADX INFO: loaded from: classes.dex */
public class MainActivity extends Activity {
    private EditText inputField;

    @Override // android.app.Activity
    protected void onCreate(Bundle bundle) {
        super.onCreate(bundle);
        LinearLayout linearLayout = new LinearLayout(this);
        linearLayout.setOrientation(1);
        linearLayout.setPadding(50, 50, 50, 50);
        TextView textView = new TextView(this);
        textView.setText("Enter License Key:");
        linearLayout.addView(textView);
        this.inputField = new EditText(this);
        linearLayout.addView(this.inputField);
        Button button = new Button(this);
        button.setText("Verify");
        linearLayout.addView(button);
        button.setOnClickListener(new View.OnClickListener(this) { // from class: com.example.crackme.MainActivity.100000000
            private final MainActivity this$0;

            {
                this.this$0 = this;
            }

            @Override // android.view.View.OnClickListener
            public void onClick(View view) {
                this.this$0.checkLicense();
            }
        });
        setContentView(linearLayout);
    }

    /* JADX INFO: Access modifiers changed from: private */
    public void checkLicense() {
        String string = this.inputField.getText().toString();
        if (string.length() != 8 || !string.startsWith("77") || !string.endsWith("1")) {
            Toast.makeText(this, "Invalid Key", 0).show();
        } else {
            Toast.makeText(this, "Access Granted", 1).show();
        }
    }
}
