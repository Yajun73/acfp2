<html>
<head>
    <meta charset="utf-8">
    <link href="./assets/bootstrap.min.css" rel="stylesheet">
    <link rel="stylesheet" href="./assets/font-awesome.min.css">

    <link href="./assets/webview.css" rel="stylesheet">
    <link href="./assets/bootstrap-switch/bootstrap-switch.min.css" rel="stylesheet">

    <link href="./assets/webview.css" rel="stylesheet">
    <style type="text/css">
        .col-lg-1, .col-lg-10, .col-lg-11, .col-lg-12, .col-lg-2, .col-lg-3, .col-lg-4, .col-lg-5, .col-lg-6, .col-lg-7, .col-lg-8, .col-lg-9, .col-md-1, .col-md-10, .col-md-11, .col-md-12, .col-md-2, .col-md-3, .col-md-4, .col-md-5, .col-md-6, .col-md-7, .col-md-8, .col-md-9, .col-sm-1, .col-sm-10, .col-sm-11, .col-sm-12, .col-sm-2, .col-sm-3, .col-sm-4, .col-sm-5, .col-sm-6, .col-sm-7, .col-sm-8, .col-sm-9, .col-xs-1, .col-xs-10, .col-xs-11, .col-xs-12, .col-xs-2, .col-xs-3, .col-xs-4, .col-xs-5, .col-xs-6, .col-xs-7, .col-xs-8, .col-xs-9 {
                position: relative;
                min-height: 1px;
                padding-right: 3px;
                padding-left: 1px;
        }

        .panel-body {
        padding: 2px;
        }


    </style>
    <title>Dashboard</title>
</head>

<body>
    <?php
        $pin_items = [
            // 'MOD_RST'        => 1,
            // 'TX_DIS'     => 1,
            // 'MOD_LOPWR'      => 1,
            // 'PRG_CNTL1'      => 1,
            // 'PRG_CNTL2'      => 1,
            // 'PRG_CNTL3'      => 1,
            // 'RX_LOS'     => 1,
            // 'MOD_ABS'        => 1,
            // 'GLB_ALRM'       => 1,
            // 'PRG_ALRM1'      => 1,
            // 'PRG_ALRM2'      => 1,
            // 'PRG_ALRM3'      => 1
            'MRST'      => 1,
            'TXD'       => 1,
            'LPW'       => 1,
            // 'PCNTL1'    => 1,
            // 'PCNTL2'    => 1,
            // 'PCNTL3'    => 1,
            'RXLOS'     => 0,
            // 'MABS'      => 0,
            // 'GALRM'     => 0,
            // 'PALRM1'    => 0,
            // 'PALRM2'    => 0,
            // 'PALRM3'    => 0
        ];
    ?>

    <?php include 'menu.php' ?>

<!--     <h1>Dashboard</h1> -->
    <div class="row">
      <div class="col-md-3">
            <div class="panel panel-default">
              <div class="panel-heading">
                <h3 class="panel-title">Connect 
                    <!-- <i class="glyphicon glyphicon-link"></i> -->
                    &nbsp;&nbsp;&nbsp;&nbsp;
                     <a href="dashboard1.php"><i style="font-size:19px" class='glyphicon glyphicon-refresh'></i></a>
                </h3>
              </div>
              <div class="panel-body">
                <table class="table table-condensed">
                    <tr>
                        <td>COM Port</td>
                        <td>
                            <select id="port_val" style="width:120px; height:30px">
                            </select>
                        </td>
                      <td>
                            <span class="pull-right">
                                <button class="btn btn-primary" id="btn_set_device_settings">
                                Set
                                </button>
                            </span>
                        </td>
                    </tr>

                    <tr class="hide">
                        <td>Baudrate</td>
                        <td></td>
                        <td><input type="text" style="width:120px; height:30px" id="baudrate_val"></td>
                    </tr>

                    <tr >
                        <td colspan=3>
                            <span class="pull-right">
                                <span style="color: #ccc;font-size: 18px;margin-right: 8px">Monitor</span>
                                <input type="checkbox" name="btn_monitor">
                            </span>
                        </td>
                    </tr>
                </table>                

                <div class="alert alert-info alert-dismissible" role="alert" id="info_bar1" style="margin-right: 3px;margin-left: 3px;">
                  <button type="button" class="close" data-dismiss="alert" aria-label="Close">
                    <span aria-hidden="true">&times;</span>
                  </button>
                  <i class="fa fa-exclamation-triangle"></i>&nbsp;
                  <br>
                  <span id="info_bar_text1"> connect info </span>
                </div>

              </div>
            </div>
      </div>

      <div class="col-md-3">
        <div class="panel panel-default">
          <div class="panel-heading">
            <h3 class="panel-title">Information</h3>
          </div>
          <div class="panel-body">

            <table class="table table-condensed">
                <tr>
                    <td width="45%">
                        Vendor Name
                    </td>
                    <td>
                        <span id="vendor_name_txt" style="color:blue;font-size: 12px">---</span>
                    </td>
                </tr>
         
                <tr>
                    <td >
                        Module Name
                    </td>
                    <td>
                        <span id="module_name_txt" style="color:blue;font-size: 12px">---</span>
                    </td>
                </tr>
         
                <tr>
                    <td >
                        S/N
                    </td>
                    <td>
                        <span id="module_sn_txt" style="color:blue;font-size: 12px">---</span>
                    </td>
                </tr>

                <tr>
                    <td >
                       Line Modulation Mode
                    </td>
                    <td>
                        <span id="dsp_working_mode_txt" style="color:blue;font-size: 12px; word-break: break-all;">---</span>
                    </td>
                </tr>
           
                <tr>
                    <td >
                       Host Signal Type
                    </td>
                    <td>
                        <span id="host_signal_type_txt" style="color:blue;font-size: 12px">---</span>
                    </td>
                </tr>           
                 <tr>
                    <td colspan=3>
                         <button class="btn btn-success pull-right" id="btn_get_mod_info1">Get</button>
                    </td>
                </tr>
      
            </table>
        
          </div>
        </div>
      </div>

      <div class="col-md-3">
        <div class="panel panel-default">
          <div class="panel-heading">
            <h3 class="panel-title">DDM</h3>
          </div>
          <div class="panel-body">
            <table class="table table-condensed">
                <tr>
                    <td>
                        TX Power (dBm)
                    </td>
                    <td class="display_resp1" width="20%">
                        <span id="tx_power_text" style="color:blue;font-size: 12px">---</span>
                        <br>
                    </td>
                </tr>

                <tr>
                    <td>
                        RX Power (dBm)
                    </td>
                    <td class="display_resp1">
                        <span id="rx_power_text" style="color:blue;font-size: 12px">---</span>
                    </td>
                </tr>

                <tr>
                    <td>
                        Siop (dBm)
                    </td>
                    <td class="display_resp1">
                        <span id="siop_text" style="color:blue;font-size: 12px">---</span>
                    </td>
                </tr>

                <tr>
                    <td>
                        OSNR (dB)
                    </td>
                    <td class="display_resp1">
                        <span id="osnr_text" style="color:blue;font-size: 12px">---</span>
                    </td>
                </tr>

                <tr>
                    <td>
                        Case Temperature (ºC)
                    </td>
                    <td class="display_resp1">
                        <span id="case_temp_text" style="color:blue;font-size: 12px">---</span>
                    </td>
                </tr>

                <tr>
                    <td>
                        Vcc (V)
                    </td>
                    <td class="display_resp1">
                        <span id="vcc_text" style="color:blue;font-size: 12px">---</span>
                    </td>
                </tr> 

                <tr>
                    <td>
                        Power Consumption (W)
                    </td>
                    <td class="display_resp1">
                        <span id="cfpwr_txt" style="color:blue;font-size: 12px">---</span>
                    </td>
                </tr> 
                

                 <tr>
                    <td colspan=3>
                        <span class="pull-right">
        
                        <button id="btn_get_ddm_values" class="btn btn-success">Get</button>
                        </span>
                    </td>
                </tr>

            </table>

          </div>
        </div>
      </div>

      <div class="col-md-3">
        <div class="panel panel-default">
          <div class="panel-heading">
            <h3 class="panel-title">Settings</h3>
          </div>
          <div class="panel-body">
            <table class="table table-condensed">

                <tr>
                    <td>
                        TX Power (dbm)
                    </td>
                    <td>
                        <input type="text" id="tx_power_val" style="color:blue;font-size: 12px" spellcheck="false">
                    </td>
                </tr>
                 <tr>
                    <td colspan=3>
                         <button id="btn_set_tx_power" class="btn btn-primary pull-right">Set</button>
                    </td>
                </tr>

            </table>
          </div>
        </div>
      </div>
    </div>

    <div class="row">
      <div class="col-md-3">
        <div class="panel panel-default">
          <div class="panel-heading">
            <h3 class="panel-title">MSA Pin</h3>
          </div>
          <div class="panel-body">
            <table class="table table-condensed">
                <tr>
                    <td width="35%">
                        Module State
                    </td>
                    <td>
                         <span id="curr_state_txt" style="color:blue;font-size: 12px">---</span>
                    </td>
                </tr>   
                        <?php 
                            foreach ($pin_items as $key => $value) {
                        ?>
                            <tr>
                                <td width="38%">
                                    <?php echo $key; ?>
                                </td>
                                <td>
                                    <span id="<?php echo 'pin_'. $key ?>">
                                    </span>
                                    <?php if($value ==1) {?>
                                    &nbsp;&nbsp;&nbsp;&nbsp;
                                    <input  name = "cb_abc" onclick="cb_pin_evt('<?php echo $key; ?>')" class="my_checkbox" id="<?php echo 'cb_pin_'. $key ?>" type="checkbox">
                                    <?php } ?>
                                </td>
                            </tr>
                        <?php
                            }
                        ?>
                        <tr>
                            <td colspan="3">
                                <span class="pull-right">
                                <button class="btn btn-success" id="btn_get_msapin">
                                Get
                                <i id="btn_get_msapin_loading" class="fa fa-refresh fa-spin fa-fw"></i>
                                </button>
                                </span>
                            </td>
                        </tr>
                    </table>        
          </div>
        </div>
      </div>


      <div class="col-md-3">
        <div class="panel panel-default">
          <div class="panel-heading">
            <h3 class="panel-title">Laser</h3>
          </div>
          <div class="panel-body">
            <table class="table table-condensed">
                <tr>
                    <td  width="38%">
                        Frequency (THz)
                    </td>
                    <td>
                        <span id="itla_freq_text" style="color:blue;font-size: 12px">---</span>
                    </td>
                    <td>
                        <button id="btn_get_itla_current_values" class="btn btn-success">Get</button>
                    </td>                    
                </tr>

                <tr>
                    <td>
                    Frequency (THz)
                    </td>
                    <td>
                        <input id="laser_settings_freq" type="text" style="width:120px; height:30px;color:blue;font-size: 12px" spellcheck="false">  
                    </td>
                    <td>
                        <button id="btn_set_laser_settings_freq" class="btn btn-primary">Set</button>
                    </td>
                </tr>        
        </table>
        
          </div>
        </div>
      </div>

      <div class="col-md-3">
        <div class="panel panel-default">
          <div class="panel-heading">
            <h3 class="panel-title">MDIO R/W</h3>
          </div>
          <div class="panel-body">
            <table class="table table-condensed">
                <tr>
                <td width="40%">
                <span class="prefix">Register Address</span> 
                </td>

                <td>
                <span class="prefix">0x</span> 
                <input type="text" id="mdio_reg" spellcheck="false" class='reg_field' style="width:120px; height:30px;color:blue;font-size: 12px">
                </td>
                </tr>
                
                <tr>
                <td>
                <span class="prefix">Hex Value</span>
                </td>

                <td>
                <span class="prefix">0x</span> 
                <input type="text" class="reg_field" spellcheck="false" style="width:120px; height:30px;color:blue;font-size: 12px" id="hex_ret1" title="HEX Format" onkeyup="verify_and_convert1()">
                </td>
                </tr>

                <tr>
                <td>
                <span class="prefix">Dec Value</span>
                </td>

                <td>
                <span class="prefix">&nbsp;&nbsp;&nbsp;&nbsp;</span> 
                <input type="text" class="reg_field" spellcheck="false" style="width:120px; height:30px;color:blue;font-size: 12px" id="dec_ret1" title="DEC Format" onkeyup="verify_and_convert2()">
                </td>
                </tr>

                <tr>
                <td colspan="3">
                    <span class="pull-right">
                    <button id="btn_get_mdio_val" class="btn btn-success">Read</button>
                    &nbsp;&nbsp;
                    <button id="btn_set_mdio_val" class="btn btn-primary">Write</button>
                    </span>
                </td>
                </tr>


            </table>
        
          </div>
        </div>
      </div>

    <div class="col-md-3">
        <div class="panel panel-default">
          <div class="panel-heading">
            <h3 class="panel-title">FEC</h3>
          </div>
          <div class="panel-body">
            <!-- DSP post Fec/pre-fec BER, RX_LOL -->
            <table class="table table-condensed">
            <!--8. B5C3-B5C4 -->
            <tr>
                <td width="45%">
                     DSP Post FEC
                </td>
                <td>
                    <!-- <input id="fuccopi_status" type="text" style="width:120px;  height:30px; font-size:32" >         -->

                    <span id="dsp_post_fec" style="color:blue;font-size: 12px">---</span>
                </td>

                <td class="hide">
                    <button id="btn_get_dsp_post_fec" class="btn btn-success pull-right">Get</button>
                </td>
            </tr>
            <tr>
                <td>
                    PRE-FEC BER 
                </td>
                <td>
                    <!-- <input id="pre_fec_ber" type="text" style="width:120px;  height:30px; font-size:32" >        -->
                    <span id="pre_fec_ber" style="color:blue;font-size: 12px">---</span>
                </td>

                <td class="hide">
                    <button id="btn_get_pre_fec_ber" class="btn btn-success pull-right">Get</button>
                </td>
            </tr>

           <!--9. B01D.4 -->
            <tr>
                <td>
                    RX_NETWORK_LOL
                </td>
                <td>
                    <i id="rx_net_lol" class='glyphicon glyphicon-stop' style="font-size:24"></i>
                </td>

                <td class="hide">
                    <button id="btn_get_rx_lol" class="btn btn-success pull-right">Get</button>
                </td>

            </tr>

            <tr>
                <td colspan="3">
                   <button id="btn_get_prbs_all" class="btn btn-success pull-right">Get</button>
                </td>
            </tr>
        </table>
        
          </div>
        </div>
      </div>

    </div>



    <br><br>

    <script src="./assets/jquery.min.js"></script>
    <script src="./assets/bootstrap.min.js"></script>   
    <!-- <script src="./assets/echarts.js"></script>    -->
    <script src="./assets/bootstrap-switch/bootstrap-switch.min.js"></script>   


    <script type="text/javascript">
        var connect = false;
        //connect
        function check_connect_status()
        {
            $("#info_bar1").hide();
            url = "cgi/cgi_host.php?opt=check_connect_status";
            $.get(url, function(data, status){
                //console.log(data);
                if(data == 'connect_error')
                {
                    $("#info_bar_text1").html("Please check COM port connectivity ...");
                    $("#info_bar1").show();
                    connect = false;
                }
                else
                    connect = true;

            });
        }

        function btn_get_device_settings()
        {
            url = "cgi/cgi_settings.php?opt=get_settings_1";
            $.get(url, function(data, status){
                console.log(data)
                d = JSON.parse(data)
                console.log(d)
                $("#baudrate_val").val(d.baudrate);
                $("#port_val").html(d.port);
            });
        }

        //mod info
        function btn_get_mod_info1()
        {
            check_connect_status();
            if (connect)
            {
                url = "cgi/cgi_settings.php?opt=btn_get_mod_info1";
                $.get(url, function(data, status){
                    console.log(data);
                    d = data.split(',');
                    $("#vendor_name_txt").html(d[0]);
                    $("#module_name_txt").html(d[1]);
                    $("#module_sn_txt").html(d[2]);
                    $("#dsp_working_mode_txt").html(d[3]);
                    $("#host_signal_type_txt").html(d[4]);  
                });                
            }            
        }

        //ddm
        var t;



        function btn_get_ddm_values()
        {
            check_connect_status();
            if (connect)
            {
                url = "cgi/cgi_ddm.php?opt=btn_get_ddm_values";
                $.get(url, function(data, status){
                    console.log(data);
                    ret = data.split(',')
                    $("#tx_power_text").html(ret[0]);
                    $("#rx_power_text").html(ret[1]);
                    $("#siop_text").html(ret[2]);
                    $("#osnr_text").html(ret[13]);
                    $("#case_temp_text").html(ret[3]);
                    $("#vcc_text").html(ret[4]);
                    // $("#dsp_junction_temp_text").html(ret[5]);
                    // $("#dsp_avg_temp_text").html(ret[6]);

                    // $("#dt1_hrx2_text").html(ret[5]);
                    // $("#dt2_lrx_text").html(ret[6]);
                    // $("#dt3_ltx_v_text").html(ret[7]);
                    // $("#dt4_htx_top_0_text").html(ret[8]);

                    // $("#Laser_Bias_Current_text").html(ret[9]);
                    // $("#ITLA_Case_Temperature_text").html(ret[10]);
                    // $("#ITLA_Laser_Temperature_text").html(ret[11]);
                    // $("#Rx_Input_Total_Power_text").html(ret[12]);

                    $("#tx_power_val").val(ret[12]);

                    //get power
                    // var cfpwr_get_p1 = $("#cfpwr_get_p1").val();
                    // console.log("btn_get_cfpwr...");
                    var cfpwr_get_p1 = "-g"
                    url = "cgi/cgi_host.php?opt=btn_get_cfpwr"+ "&cfpwr_get_p1=" + cfpwr_get_p1;
                    $.get(url, function(data, status){
                        console.log(data);
                        $("#cfpwr_txt").html(data);
                    }); 
                 
                });                
            }

        }

        function update_ddm_vals()
        {
            btn_get_mod_info1();
            btn_get_ddm_values();
            get_msapin();
            curr_state_txt_get();

            btn_get_itla_current_values();

            btn_get_rx_lol();
            btn_get_dsp_post_fec();
            btn_get_pre_fec_ber();

            t = setTimeout(update_ddm_vals, 6000);
        }

        function stop_update_ddm_vals()
        {
            clearTimeout(t);
        }

        //msa pin
        function curr_state_txt_get(){
            url = "cgi/cgi_host.php?opt=curr_state_txt_get";
            $.get(url, function(data, status){
                console.log(data);
                $("#curr_state_txt").html(data);
            });
        }       
         
        function get_msapin()
        {
            url = "cgi/cgi_host.php?opt=get_msapin"
            $.get(url, function(data, status){
        
            d = JSON.parse(data);
            console.log(d);
            
            $.each(d,function(index,value){
                console.log(index);
                $("#pin_" + index).html(value);


                if(value == 1)
                    $("#cb_pin_" + index).attr("checked", true);
                else
                    $("#cb_pin_" + index).attr("checked", false);
            });
            $("#btn_get_msapin_loading").hide();                    
              
            });
        }


        $("#btn_get_msapin").click(function () {
            check_connect_status();
            if (connect)
            {
                $("#btn_get_msapin_loading").show();
                curr_state_txt_get();
                get_msapin();
            }
        });


        function cb_pin_evt(idx)
        {
            if ($("#cb_pin_"+ idx).is(':checked')) 
                val = 1;
            else
                val = 0;
            //alert(idx + ": " +val);

            $.post("cgi/cgi_host.php?opt=set_msapin",
            {
                idx:idx,
                val:val
            },
                function(data,status){
                console.log("data: " + data);
                $("#pin_" + idx).html(val);
            });
        }
        function curr_state_txt_get(){
            url = "cgi/cgi_host.php?opt=curr_state_txt_get";
            $.get(url, function(data, status){
                console.log(data);
                $("#curr_state_txt").html(data);
            });
        }


        //mdio r/w
        function hex_verify(my_str)
        {
            var my_pattern = /^([a-fA-F0-9]+)$/;
            return my_pattern.test(my_str);
        }

        function dec_verify(my_str)
        {
            var my_pattern = /^\d+$/;
            return my_pattern.test(my_str);
        }


        function convert_hex2dec(my_str)
        {
            $("#dec_ret1").val( parseInt('0x' + my_str) );
        }

        function convert_dec2hex(my_str)
        {
            $("#hex_ret1").val(parseInt(my_str).toString(16).toUpperCase());
        }

        function verify_and_convert1()
        {
            convert_hex2dec($("#hex_ret1").val());
            $("#hex_ret1").val( $("#hex_ret1").val().toUpperCase() );
        }

        function verify_and_convert2()
        {
            convert_dec2hex($("#dec_ret1").val());
        }        

        //prbs
        function btn_get_rx_lol()
        {
            check_connect_status();
            if (connect)
            {
                console.log("btn_get_rx_lol...");
                url = "cgi/cgi_prbs.php?opt=btn_get_rx_lol";
                $.get(url, function(data, status){
                    console.log(data);

                    if(data == 1)
                            $("#rx_net_lol").attr("class", "glyphicon glyphicon-stop status_red");
                    else
                            $("#rx_net_lol").attr("class", "glyphicon glyphicon-stop status_green");                    
                });                 
            }            
        }

        function btn_get_dsp_post_fec()
        {
            check_connect_status();
    
            // if (connect && ($("#curr_state_txt").html() == 'Ready') )
            if (connect )
            {
                url = "cgi/cgi_prbs.php?opt=btn_get_dsp_post_fec";
                $.get(url, function(data, status){
                    console.log(data);
                    $('#dsp_post_fec').html( data );
                });                 
            }            
        }

        function btn_get_pre_fec_ber()
        {
            check_connect_status();

            // if (connect && ($("#curr_state_txt").html() == 'Ready') )
            if (connect )
            {
                url = "cgi/cgi_prbs.php?opt=btn_get_pre_fec_ber";
                $.get(url, function(data, status){
                    console.log(data);
                    $('#pre_fec_ber').html( data );
                });                 
            }
        }

        //laser
        function btn_get_itla_current_values()
        {
            check_connect_status();
            if (connect)
            {
               console.log("btn_get_itla_current_values...");
                url = "cgi/cgi_itla.php?opt=btn_get_itla_current_values";
                $.get(url, function(data, status){
                    console.log(data);
                    ret = data.split(',')
                    $("#itla_freq_text").html(ret[0]);
                    // $("#itla_power_text").html(ret[1]);
                    // $("#itla_temp_text").html(ret[2]);
                    // $("#itla_freq_offset_text").html(ret[3]);
                });               
            }
        }

        $(document).ready(function(){
            check_connect_status();
            btn_get_device_settings();
            $("#btn_get_msapin_loading").hide();

            // connect
            $("#btn_set_device_settings").click(function(){
                device_port_val     = $("#port_val").val();
                device_baudrate_val = $("#baudrate_val").val();

                if(device_port_val=="" || device_baudrate_val=="")
                {
                    alert("Invalid value.");
                    return false;
                }

                url = "cgi/cgi_settings.php?opt=set_settings_1" + "&device_port_val=" + device_port_val + "&device_baudrate_val=" + device_baudrate_val;
                $.get(url, function(data, status){
                    console.log(data)
                    $("#info_bar_text").html(data);
                    $("#info_bar").show();
                });
            });

            //information
            $("#btn_get_mod_info1").click(function(){
                btn_get_mod_info1();
            });

            //ddm
            $("[name='btn_monitor']").bootstrapSwitch(
                {  
                    onText:"ON",  
                    // onText:"<i class='glyphicon glyphicon-eye-open'></i>",
                    offText:"OFF",  
                    // offText:"<i class='glyphicon glyphicon-eye-close'></i>",
                    onColor:"success",  
                    offColor:"default",  
                    size:"small",  
                    onSwitchChange:function(event,state){  
                        if(state==true){  
                           console.log('ON...');  
                           update_ddm_vals();
                        }else{  
                           console.log('OFF...');  
                           stop_update_ddm_vals();
                        }  
                    }  
                }
            );

            $("#btn_get_ddm_values").click(function(){
                console.log("btn_get_ddm_values...");
                btn_get_ddm_values();
            });

            $("#btn_set_tx_power").click(function(){
                var tx_power_val =  $("#tx_power_val").val();
                console.log("btn_set_tx_power...");
                url = "cgi/cgi_ddm.php?opt=btn_set_tx_power" + "&tx_power_val=" + tx_power_val;
                $.get(url, function(data, status){
                    console.log(data);
                });
            });

            //laser
            $("#btn_set_laser_settings_freq").click(function(){
                check_connect_status();
                if (connect)
                {
                    var laser_settings_freq =  $("#laser_settings_freq").val();
                    console.log("btn_set_laser_settings_freq...");
                    url = "cgi/cgi_itla.php?opt=btn_set_laser_settings_freq" + "&laser_settings_freq=" + laser_settings_freq;
                    $.get(url, function(data, status){
                        console.log(data);
                    });
                }

            }); 

            $("#btn_get_itla_current_values").click(function(){
                btn_get_itla_current_values();
            });     


            //mdio r/w
            $("#btn_set_mdio_val").click(function(){

                    mdio_reg    = $("#mdio_reg").val();
                    hex_ret1    = $("#hex_ret1").val();
                    dec_ret1    = $("#dec_ret1").val();

                    if (!hex_verify(mdio_reg))
                    {
                        alert('mdio_reg invalid.');
                        $("#mdio_reg").focus();
                        return false;
                    }

                    if (!hex_verify(hex_ret1))
                    {
                        alert('value invalid.');
                        $("#hex_ret1").focus();
                        return false;
                    }

                    if (!dec_verify(dec_ret1))
                    {
                        alert('value invalid.');
                        $("#dec_ret1").focus();
                        return false;
                    }

                    url = "cgi/cgi_ddm.php?opt=btn_set_mdio_val" + "&mdio_reg=" + mdio_reg + "&mdio_val=" + hex_ret1;
                    
                    $.get(url, function(data, status){
                        console.log(data);
                        toastr["success"]("Register write ok.");
                    });
                });

            $("#btn_get_mdio_val").click(function(){
                    mdio_reg    = $("#mdio_reg").val();


                    if (!hex_verify(mdio_reg)) 
                    {
                        alert('mdio_reg invalid.');
                        $("#mdio_reg").focus();
                        return false;
                    }

                    url = "cgi/cgi_ddm.php?opt=btn_get_mdio_val" + "&mdio_reg=" + mdio_reg;
                    $.get(url, function(data, status){
                        console.log(data);
                        $("#hex_ret1").val( parseInt(data).toString(16).toUpperCase() );

                        $("#dec_ret1").val( data );
                    });
            });      

            //prbs
            $("#btn_get_rx_lol").click(function(){
                btn_get_rx_lol();
            });

            $("#btn_get_dsp_post_fec").click(function(){
                    btn_get_dsp_post_fec();
                    // DSP Post FEC                  
                });

            $("#btn_get_pre_fec_ber").click(function(){
                btn_get_pre_fec_ber();
                //PRE-FEC BER                
            });

            $("#btn_get_prbs_all").click(function(){
                btn_get_rx_lol();
                btn_get_dsp_post_fec();
                btn_get_pre_fec_ber();
            });



        });

    </script>

</body>
</html>

